# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/).

## [Unreleased]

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
