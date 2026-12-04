# Installing Desktop Pet

## Option A: pip (recommended if you have Python)

**Requirements:** 64-bit Windows 10/11 and 64-bit Python 3.9 or newer.
Check with `py -c "import struct; print(struct.calcsize('P')*8)"`, which should print `64`.

Install:

```bat
py -m pip install desktoppet-1.0.0-py3-none-win_amd64.whl
```

Start:

```bat
desktoppet
```

If Windows says `desktoppet` is not recognised, Python's `Scripts` folder
isn't on your PATH. Use this instead (it does the same thing):

```bat
py -m desktoppet
```

Upgrade (notes, tasks and settings are kept):

```bat
py -m pip install --upgrade desktoppet-1.1.0-py3-none-win_amd64.whl
```

Uninstall (your data stays in `%LOCALAPPDATA%\DesktopPet` unless you delete it):

```bat
py -m pip uninstall desktoppet
```

**Start automatically when you sign in (optional).** Press `Win+R`, type
`shell:startup`, and in that folder create a shortcut whose target is
`pythonw -m desktoppet`.

## Option B: portable zip (no Python needed)

1. Download `DesktopPet-1.0.0-windows-portable.zip` from the GitHub release.
2. Unzip it anywhere, e.g. `C:\Users\you\Apps\DesktopPet`.
3. Double-click `desktoppet.exe`. Optionally right-click it and choose
   *Send to > Desktop (create shortcut)*.

To upgrade, quit the pet, then replace the folder with the new version.

## Using it

| | |
|---|---|
| Tap the pet | Open the notepad and To-Do panel |
| Tap twice | Sleep / wake |
| Tap three times | Quit Desktop Pet |
| Drag | Move the pet |
| Right-click | Menu (characters, auto-rotate, quit) |

Your data lives in `%LOCALAPPDATA%\DesktopPet\`. Back up `notes.db` to keep
your notes safe.
