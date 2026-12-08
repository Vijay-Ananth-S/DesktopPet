# Desktop Pet

A lightweight Windows desktop companion written in C++17 and Qt 6. A small
cat or dog sits on your desktop, changes into a different animal every five
minutes, and doubles as a floating notepad and To-Do tracker.

![Characters](docs/images/characters.png)

![Notes and tasks](docs/images/screenshot.png)

![Reminder](docs/images/reminder.png)

## What it does

| Action | Result |
|---|---|
| **Tap the pet once** | Opens the notepad and the To-Do panel |
| **Tap twice** | Puts the pet to sleep (tap twice again to wake it) |
| **Tap three times** | Closes Desktop Pet (your notes are saved first). Your PC is never shut down. |
| **Drag the pet** | Moves it anywhere on screen |
| **Rub the mouse over the pet** | Hearts and a purr (or a happy woof) |
| **Right-click the pet** | Menu: sleep, characters, auto-rotate, little walks, speech bubbles, quit |

* Five original characters (Mochi, Pepper, Luna, Biscuit, Kumo) rotate every
  five minutes with a fade, including while sleeping or while you type.
* Each non-empty line in the notepad becomes a task. Editing a line edits the
  task, deleting a line deletes it, and there's no Save button.
* The To-Do panel lets you tick tasks done, edit them (double-click), delete
  them, filter All / Active / Done, and shows total, completed, pending and a
  progress percentage.
* Add a time to any task (`Call mum @18:30`, `Pay rent @7pm`) and the pet
  reminds you with a speech bubble and a Windows notification.
* The pet has a personality: it greets you, celebrates finished tasks with a
  jump and hearts, naps when you're away, and goes for little walks.
* Everything is saved automatically to `%LOCALAPPDATA%\DesktopPet\`
  (`notes.db`, `settings.json`, `logs\`), never inside the installed package.

## Install (colleagues)

You need **64-bit Windows 10/11** and **64-bit Python 3.9 or newer**. No
compiler, Qt, CMake or Git is needed.

```bat
py -m pip install desktoppet-1.2.0-py3-none-win_amd64.whl
desktoppet
```

Upgrade to a new version (your notes and settings are kept):

```bat
py -m pip install --upgrade desktoppet-1.3.0-py3-none-win_amd64.whl
```

No Python? Download `DesktopPet-1.2.0-windows-portable.zip` from the GitHub
release instead, unzip it anywhere, and run `desktoppet.exe`.

Full details: [docs/INSTALL.md](docs/INSTALL.md).

## Develop

**New here? Start with [docs/WINDOWS-GUIDE.md](docs/WINDOWS-GUIDE.md)**, a step-by-step guide
for downloading, building and installing the pet on Windows.

* [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): how the app is put together (start here)
* [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md): setting up VS Code, building, testing, releasing
* [docs/TESTING.md](docs/TESTING.md): the manual pre-release checklist
* [CHANGELOG.md](CHANGELOG.md)

Quick start on a set-up dev PC:

| Command | What it does |
|---|---|
| **`build_code.bat`** | **One click: check tools, build, test, and write a fresh `.whl` to `output\`** (also Ctrl+Shift+B in VS Code) |
| `scripts\build.bat` | Configure and build (Release) |
| `scripts\test.bat` | Run the unit tests |
| `scripts\run.bat` | Start the pet with a fast 10-second rotation for testing |
| `scripts\package.bat` | Build the wheel and portable zip into `dist\` |

## License

MIT. The character artwork in `assets/` is original to this project.
