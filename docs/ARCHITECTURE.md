# Desktop Pet: Architecture

This document answers the seven design questions from the project brief. Read
it before the code: every source file starts with a comment that refers back
to the ideas here.

---

## 1. The complete application architecture

The app is split into **layers**. Lower layers never depend on higher ones.

```
┌──────────────────────────────────────────────────────────────────────┐
│ main/          Application (composition root: creates + wires all)   │
├──────────────────────────────────────────────────────────────────────┤
│ GUI views      PetWindow      NotepadWindow      TodoWindow          │  Qt Widgets
│ (draw + report user input, contain no rules)                         │
├──────────────────────────────────────────────────────────────────────┤
│ Controllers    PetController  PetAnimator  NotepadController         │  Qt Core (signals,
│ (connect views to logic, own timers)        CharacterLibrary         │   timers, JSON)
│                SettingsManager  Logger  AppPaths                     │
├──────────────────────────────────────────────────────────────────────┤
│ Core logic     CharacterManager  TapCounter  LineTaskSync            │  Pure C++17,
│ (no Qt at all, fully unit-tested)  TodoManager  Task  DatabaseManager│   no Qt
├──────────────────────────────────────────────────────────────────────┤
│ Storage        SQLite (notes.db)        settings.json        logs/   │
└──────────────────────────────────────────────────────────────────────┘
```

CMake builds this as three targets:

| Target | Contents | Depends on |
|---|---|---|
| `desktoppet_core` (static lib) | `CharacterManager`, `TapCounter`, `Task`, `TodoManager`, `LineTaskSync`, `DatabaseManager` | SQLite only |
| `desktoppet_qt` (static lib) | windows, controllers, settings, logging, UI theme | core + Qt |
| `desktoppet` (exe) | `main.cpp`, `Application.cpp` | both |

Source layout (refined from the brief):

```
src/
  main/      main.cpp, Application.{h,cpp}
  pet/       PetWindow, PetAnimator, PetController, CharacterManager,
             CharacterLibrary (loads assets), TapCounter (1/2/3-tap gestures)
  pet/       ...also PetBehaviour (personality: talk, celebrate, nap, walk),
             SpeechBubble, IdleTracker (pure logic: is the user away?)
  reminders/ Reminder (pure logic: parse "@18:30", decide when due), ReminderService
  notepad/   NotepadWindow, NotepadController, LineTaskSync (the diff algorithm)
  todo/      TodoWindow, TodoManager, Task, ITaskStore (storage interface)
  storage/   DatabaseManager (SQLite), SettingsManager (settings.json)
  ui/        Theme (colours, fonts, light/dark), FloatingCard (modern window shell)
  common/    AppConfig.h, PetState.h, AppPaths, Logger
assets/      cats/cat_0N/, dogs/dog_0N/  (one folder per character), icons/
python/      desktoppet/ (the tiny wheel launcher, no app logic)
tests/       GoogleTest unit tests
```

**Why this shape?** The rules that matter (when to rotate, how lines map to
tasks, how data is saved) live in plain C++ that can be tested in
milliseconds without opening a window. The GUI is a thin skin that can be
redesigned without touching those rules.

**Future features** plug in as new modules wired up in `Application.cpp`:
a `ReminderManager` would read tasks from `TodoManager` and show tray
notifications; a second pet is a second `PetWindow` + `PetController`; new
animals are just new asset folders.

---

## 2. How the Qt GUI and the C++ logic interact

Qt's **signals and slots** connect the pieces. A *signal* is an event a class
announces ("I was tapped twice"); a *slot* is a function that reacts. The
classes don't know about each other; `Application.cpp` connects them:

```cpp
// Application.cpp
connect(m_notepad, &NotepadWindow::textEdited,
        m_notepadController, &NotepadController::onTextEdited);
```

The flow for every interaction is the same:

```
 user input ──► View (QWidget) ──signal──► Controller ──calls──► Core logic
                     ▲                                               │
                     └──────────── refresh / signal ◄────────────────┘
```

Examples:

* **Tapping the pet.** `PetWindow::mouseReleaseEvent` feeds clicks to
  `TapCounter`, which decides 1, 2 or 3 taps. `PetWindow` emits
  `tapped(count)`, and `PetController` turns it into `notepadRequested()`,
  `toggleSleep()` or `quitRequested()`.
* **Ticking a task.** `TodoWindow` emits `completionToggled(id, true)`, then
  `TodoManager::setCompleted` updates memory and writes SQLite. Its listener
  then calls `TodoWindow::refresh(...)` with new counts.

The core classes (`TodoManager`, `CharacterManager`) are not `QObject`s. They
use a plain `std::function` listener or return values instead of signals,
which keeps them Qt-free.

---

## 3. How the five-minute animal rotation works

Three classes share the job:

| Class | Responsibility |
|---|---|
| `CharacterManager` (pure C++) | *Which* character and *when*. Stores `nextRotation` as a `steady_clock` time point. |
| `PetController` | A 1-second `QTimer` heartbeat calls `manager.update(now)`. If it returns a new index, it starts a transition. |
| `PetAnimator` | Fades opacity 1 → 0 (400 ms), emits `transitionMidpoint()`, then fades 0 → 1. |

```
QTimer (1 s) ─► CharacterManager::update(now) ─► index 3? ─► PetAnimator fade-out
                                                                    │ opacity = 0
                             PetWindow::setCharacter(Biscuit) ◄─────┘ midpoint
                                                                    │
                                                               fade-in to 1
```

Why compare timestamps instead of counting 300 timer ticks? Timers drift and
may be delayed when the PC is busy. Comparing against a fixed deadline is
always accurate to about one second.

**Timer policy** (tested in `tests/CharacterManagerTest.cpp`):

* Rotation goes 1 → 2 → 3 → 4 → 5 → 1 … using `(index + 1) % count`.
* **Manual selection** shows the chosen animal immediately and restarts the
  countdown: the next automatic change is a full 5 minutes later, continuing
  from the chosen animal.
* **Auto-rotate off** freezes the current animal. Turning it back on starts a
  fresh 5-minute countdown.
* **After the PC sleeps** for an hour, the pet advances only one animal, not
  twelve in a row.
* **Sleeping pets keep rotating.** The animator's state is separate from the
  character, so the new animal appears already asleep.
* Rotation never touches notes, tasks or settings. Only the artwork changes,
  and the chosen character id is saved.

**Characters are data, not code.** `CharacterLibrary` scans `assets/` for any
folder with a `character.json`:

```json
{
  "id": "cat_01", "name": "Mochi", "species": "cat", "order": 1,
  "layers": { "tail": "tail.svg", "body": "body.svg", "head": "head.svg",
              "headBlink": "head_blink.svg", "sleep": "sleep.svg" },
  "pivots": { "tail": [138, 178], "head": [100, 122] },
  "motion": { "tailWagDegrees": 9, "tailWagHz": 0.45, "headTiltDegrees": 4 },
  "eyes": { "centers": [[78, 78], [122, 78]], "whiteRadii": [14, 15],
            "irisRadius": 10.8, "pupilRadius": 5.6, "maxOffset": 4.0,
            "irisColor": "#62C25A" },
  "sleepBubbleAnchor": [70, 118]
}
```

**Layered animation.** An awake pet is painted as three layers, each with
its own movement, which is what makes it feel like an animated character:

| Layer | Movement |
|---|---|
| `tail.svg` | Rotates around `pivots.tail` on a sine wave; wags 1.8× faster when the cursor is within ~220 px |
| `body.svg` | Breathing: a slight stretch anchored at the floor |
| `head.svg` / `head_blink.svg` | Bobs with the breath, sways slowly, and leans towards the cursor (smoothed) |
| `sleep.svg` | Whole curled-up pose, slow deep breathing, floating "z"s |

To add a sixth animal, copy a folder, edit the SVGs and JSON, and restart.
No C++ changes are needed.

**Eye tracking.** `head.svg` has empty eye whites. `PetWindow` draws the
iris (with a gradient and dark rim), the pupil, an eyelid shadow and two
catch-lights, clipped to the eye white and offset towards `QCursor::pos()`
(a read of the pointer position, never a system-wide hook). This stops
while asleep.

**CPU use.** SVGs are rendered once into pixmaps per character. Painting runs
at 20 fps awake, 8 fps asleep and 40 fps only during the half-second fade.

### Behaviours and reminders (added in 1.2.0)

`PetBehaviour` is the pet's personality. It never changes state directly;
it asks `PetController` (sleep/wake) and `PetAnimator` (jump, hearts, walking),
so behaviours can be added or removed without touching the core pet.

| Behaviour | Trigger | Logic lives in |
|---|---|---|
| Greeting | 1.2 s after start | `PetBehaviour::greet` |
| Nudge | every 40 min while tasks are pending | `PetBehaviour::nudge` |
| Celebrate | a task is ticked (`TodoWindow::completionToggled`) | `PetBehaviour::celebrate` |
| Petting | ~650 px of mouse movement over the pet without clicking | `PetWindow` then `PetBehaviour::onPetted` |
| Auto-nap / wake | mouse still for 10 min / moves again | `IdleTracker` (pure, tested) |
| Walk | random 35-90 s, only when awake and not held | `PetBehaviour::startWalk` |
| Reminder | `ReminderService` every 15 s | `ReminderParser` + `ReminderScheduler` (pure, tested) |

Reminder rules: the first `@time` in a task (`@18:30`, `@9.15`, `@7pm`,
`@10:30am`) is the reminder. It fires once per day, never for completed
tasks, and only within 2 minutes of its time, so opening the app in the
afternoon doesn't replay the morning's reminders. An `@` glued to a word
(`me@work.com`) is ignored.

---

## 4. How notepad text synchronises with To-Do tasks

Rule for v1: **every non-empty line is one task.** The challenge is keeping
each line linked to the same task while the user types. Otherwise, editing
"Buy milk" to "Buy oat milk" would delete a task (losing its ticked status)
and create a new one.

`NotepadController` keeps a list of `LineEntry {text, taskId}`, one per
non-empty line. When the text changes (after 300 ms without typing),
`LineTaskSync::sync(oldEntries, newLines)` compares old and new:

1. **Longest Common Subsequence** (the algorithm behind `git diff`) finds
   lines that didn't change. They keep their task ids.
2. Between unchanged lines are **gaps**. Old and new lines in a gap are paired
   in order as **edits** (same task, new text). Extra new lines become
   **new tasks**, and extra old lines are **deleted tasks**.

```
old:  Buy milk      [#1]        new:  Buy oat milk   → update #1
      Call mum      [#2]  LCS ═══     Call mum       → keep  #2
      Water plants  [#3]  LCS ═══     Water plants   → keep  #3
                                      Pay rent       → create #4
```

Properties (each one has a unit test):

* Running sync again on the same text changes nothing, so no duplicates.
* Blank lines are ignored and don't shift the mapping.
* Two identical lines are two separate tasks.

The resulting create/update/delete operations go to `TodoManager` inside
**one SQLite transaction**, together with the note text.

**The other direction.** Editing or deleting a task in the To-Do panel makes
`NotepadController` rewrite that line of the note and emit `textReplaced`, so
an open notepad updates. Ticking a task done only changes the task.

Future formats (`- [ ] item`, `#tags`, due dates) only need a new
`extractTasks()`. The diff stays the same.

---

## 5. How SQLite stores and restores the data

`DatabaseManager` uses the official SQLite C library directly. The single
`sqlite3.c` file is downloaded and compiled in by CMake, so there's no DLL to
ship.

**Location:** `%LOCALAPPDATA%\DesktopPet\notes.db`, outside the installed
package, so reinstalling or upgrading never touches it.

**Schema (version 1):**

```sql
CREATE TABLE notes (
  id INTEGER PRIMARY KEY,            -- 1 = the notepad (room for more notes later)
  content TEXT NOT NULL DEFAULT '',  -- full notepad text
  updated_at INTEGER NOT NULL);
CREATE TABLE tasks (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  note_id INTEGER NOT NULL REFERENCES notes(id) ON DELETE CASCADE,
  text TEXT NOT NULL,
  completed INTEGER NOT NULL DEFAULT 0,
  position INTEGER NOT NULL,         -- = index of the non-empty line
  created_at INTEGER, updated_at INTEGER);
```

**Saving** is automatic. Every task change is written immediately, and notepad
edits are batched into one transaction. WAL journaling keeps writes fast and
crash-safe.

**Restoring** at start-up: load the tasks ordered by `position`, which gives
the line-to-task mapping. Then sync it against the saved note text. Normally
nothing changes; if they ever disagree (crash, manual edit), the sync repairs
them.

**Failure handling:**

| Situation | Behaviour |
|---|---|
| No database yet | Created with the current schema |
| File corrupted | Renamed to `notes.db.corrupt-<timestamp>` (kept, not deleted), a new one created, and a tray message tells the user |
| Folder not writable | In-memory database so the app still works, with a warning that nothing will be saved |
| Older schema | `PRAGMA user_version` migrations only *add* tables and columns |
| Newer schema (downgrade) | Left untouched; the app runs in memory instead of damaging it |

**Settings** live in `settings.json` (character, auto-rotate, sleeping,
window positions and visibility, shortcuts). They are written atomically
through `QSaveFile`, debounced to one write per burst of changes. A corrupted
file is renamed to `settings.json.bad` and defaults are used.

---

## 6. How the C++ application is packaged into a Windows `.whl`

A wheel is a zip file that pip unpacks into Python's `site-packages`. Ours
carries the compiled program as data:

```
desktoppet-1.0.0-py3-none-win_amd64.whl
└── desktoppet/
    ├── __init__.py, __main__.py
    ├── launcher.py          ← finds bin\desktoppet.exe and starts it, detached
    └── bin/
        ├── desktoppet.exe
        ├── Qt6Core.dll, Qt6Gui.dll, Qt6Widgets.dll, Qt6Svg.dll
        ├── platforms\qwindows.dll, imageformats\qsvg.dll, styles\...
        ├── msvcp140.dll, vcruntime140*.dll   (MSVC runtime, app-local)
        └── assets\cats\..., assets\dogs\...
```

How it is built (`scripts\package.bat` or the GitHub Action):

1. `py -m build --wheel` calls **scikit-build-core**, which runs CMake in
   Release mode.
2. CMake's `install()` rules put the exe and assets in `desktoppet/bin`, run
   **`windeployqt`** to copy the Qt DLLs and plugins, and copy the MSVC runtime
   DLLs.
3. scikit-build-core zips that together with `python/desktoppet/` into the
   wheel.
4. `pyproject.toml` declares a **gui-script** entry point, so pip creates a
   `desktoppet.exe` command in Python's `Scripts` folder that runs
   `desktoppet.launcher:main` without a console window.

**Why no pybind11?** pybind11 is for calling C++ *from* Python. We only need
Python to start a program, so a plain launcher is simpler and has one less
dependency. It also means the wheel isn't tied to one Python version: it is
tagged **`py3-none-win_amd64`**, so one file works with any 64-bit Python 3.9+
(instead of needing separate `cp311`, `cp312`, `cp313` builds).

**Version numbers** are written once, in `CMakeLists.txt`
(`project(DesktopPet VERSION 1.0.0)`). The wheel, the exe's "Properties >
Details" tab and `desktoppet --version` all read it from there.

**Upgrades are safe.** pip replaces the files in `site-packages\desktoppet\`,
and user data lives in `%LOCALAPPDATA%\DesktopPet\`, which pip never touches.

**Limits, stated plainly.** The wheel needs Python, because pip installs it
and the `desktoppet` command is a Python entry point. It does not create Start
Menu shortcuts, because pip shouldn't run setup actions. For colleagues without
Python, every release also includes **`DesktopPet-X.Y.Z-windows-portable.zip`**:
the same `bin` folder, which runs by double-clicking `desktoppet.exe`.

---

## 7. What you need on your development PC vs. colleagues' PCs

| | Your dev PC | Colleague (wheel) | Colleague (portable zip) |
|---|---|---|---|
| Windows 10/11 64-bit | ✔ | ✔ | ✔ |
| Visual Studio 2022 Build Tools ("Desktop development with C++") | ✔ | – | – |
| CMake ≥ 3.21 and Ninja (both included with VS Build Tools) | ✔ | – | – |
| Qt 6.8.3, MSVC 2022 64-bit kit (Qt Online Installer) | ✔ | – | – |
| Python 3.9+ 64-bit (for building wheels) | ✔ | ✔ | – |
| Git | ✔ | – | – |
| VS Code + C/C++ + CMake Tools extensions | ✔ | – | – |
| Internet on first build (downloads SQLite and GoogleTest once) | ✔ | – | – |
| Qt, compilers, CMake, Git, VS Code | – | **not needed** | **not needed** |

Step-by-step setup is in [DEVELOPMENT.md](DEVELOPMENT.md); colleague
instructions are in [INSTALL.md](INSTALL.md).
