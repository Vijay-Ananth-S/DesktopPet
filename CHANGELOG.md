# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added
- `build_code.bat`: one command (or double-click) that checks the tools, builds,
  runs the tests and writes a fresh wheel to `output\`, then prints its path
  and the pip install command. Options `--skip-tests` and `--install`.
- MinGW (GCC) support: `build_code.bat --setup` downloads Qt 6.8.3 for MinGW and
  the matching MinGW 13.1; new `windows-mingw-*` CMake presets; the GCC runtime DLLs
  are packed into the wheel.
- VS Code tasks: Ctrl+Shift+B runs `build_code.bat`; "Build .whl" and "Run pet"
  status-bar buttons with the recommended Tasks extension.

## [1.2.0] - 2026-12-08

### Added
- **Reminders**: write a time in a task, e.g. `Call mum @18:30`, `Pay rent @7pm`.
  At that time the pet wakes up, hops, shows the task in a speech bubble and
  Windows shows a notification. Tasks with reminders get a clock badge.
- **Speech bubbles**: greetings by time of day, gentle "N tasks left" nudges
  every 40 minutes, reactions. "Speech bubbles" in the menu turns them off
  (reminders always show).
- **Celebrations**: ticking a task makes the pet jump with hearts; finishing
  everything triggers a double hop and a party message.
- **Petting**: rub the mouse back and forth over the pet for hearts and a purr
  (or a happy woof).
- **Auto-nap**: after 10 minutes without mouse movement the pet falls asleep,
  and wakes up to greet you when you return (`napAfterMinutes` in settings.json).
- **Wandering**: every minute or so the pet takes a short walk along the
  screen, facing the way it walks, with a stepping hop and a busy tail.
  "Take little walks" in the menu turns it off.
- To-Do panel: All / Active / Done filter tabs and a "Clear completed" button.

### Changed
- Pet window is taller to leave room for jumps and hearts.

### Fixed
- A reminder no longer shows twice when the app restarts shortly after it fired
  (shown reminders are remembered in settings.json for the day).

## [1.1.0] - 2026-12-07

### Changed
- Redrawn characters in a polished cartoon style: soft shading, fluffy cheeks,
  fur details, glossy eyes with catch-lights and eyelid shadow.
- Notepad and To-Do panel redesigned as modern floating cards: rounded
  corners, soft shadow, custom header with pin and close buttons, stats
  chips, gradient progress bar, round check-boxes. Follows Windows light/dark
  mode (Qt 6.5+).
- Right-click menu restyled to match.

### Added
- Layered character animation: the tail wags (faster when the cursor is
  near), the head sways and leans towards the cursor and bobs with breathing.
- Character folders now hold `tail.svg`, `body.svg`, `head.svg`,
  `head_blink.svg` and `sleep.svg` plus pivots and motion settings in
  `character.json`.

## [1.0.0] - 2026-12-04

### Added
- Transparent, borderless, always-on-top desktop pet that can be dragged anywhere.
- Five original characters (3 cats, 2 dogs) with awake, blink and sleeping artwork.
- Automatic character rotation every 5 minutes with fade-out/fade-in; can be
  turned off; manual character choice restarts the 5-minute countdown.
- Awake state (breathing, blinking, eyes follow the mouse) and sleeping state
  (curled-up pose, slow breathing, floating "z"s).
- Tap gestures: 1 tap opens the notepad + To-Do panel, 2 taps toggle sleep,
  3 taps quit the app. Right-click menu and system-tray menu.
- Floating notepad: each non-empty line becomes a task, synchronised
  automatically (create, edit, delete) without duplicates.
- Floating To-Do panel: complete, edit, delete tasks; total / completed /
  pending counts and progress percentage; optional keep-on-top.
- SQLite storage (`notes.db`) and `settings.json` in `%LOCALAPPDATA%\DesktopPet`,
  with recovery from corrupted files; logs in `logs\`.
- Python wheel packaging (`py3-none-win_amd64`) and a portable zip.
- GoogleTest unit tests and a GitHub Actions build/release workflow.
