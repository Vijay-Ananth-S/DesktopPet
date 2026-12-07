# Developer guide

## One-time setup (Windows 10/11, 64-bit)

1. **Visual Studio 2022 Build Tools.** Install from
   <https://visualstudio.microsoft.com/downloads/> (scroll to "Tools for Visual
   Studio"). In the installer, tick **Desktop development with C++**. This
   gives you the MSVC compiler, CMake and Ninja.
2. **Qt 6.8.3.** Install with the Qt Online Installer
   (<https://www.qt.io/download-qt-installer-oss>, free account). Under
   *Qt 6.8.3*, tick **MSVC 2022 64-bit** only. The default location is
   `C:\Qt\6.8.3\msvc2022_64`. Newer Qt 6 versions also work; CI uses 6.8.3.
3. **Tell the tools where Qt is.** In a normal Command Prompt, run this once,
   then reopen VS Code and terminals:
   ```bat
   setx QT_DIR C:\Qt\6.8.3\msvc2022_64
   ```
4. **Python 3.12 (64-bit)** from <https://www.python.org/downloads/windows/>.
   Tick "Add python.exe to PATH". Only needed for building wheels.
5. **Git** from <https://git-scm.com/download/win>.
6. **VS Code.** Open the `DesktopPet` folder and accept the recommended
   extensions (C/C++, CMake Tools).

## Build, run, test

From a terminal in the project folder:

| Command | What it does |
|---|---|
| `scripts\build.bat` | Configure and build Release into `build\windows-release\` |
| `scripts\build.bat debug` | Debug build into `build\windows-debug\` |
| `scripts\test.bat` | Build, then run all unit tests |
| `scripts\run.bat` | Start the pet with a **10-second** rotation and a throw-away data folder |
| `scripts\package.bat` | Run the tests, then create `dist\*.whl` and the portable zip |

In **VS Code**: the CMake Tools status bar lets you pick the
`Windows Debug` preset, then **Build**. Press **F5** to debug. The launch
configuration already passes `--rotation-seconds 10` and a separate data
folder.

Useful command-line options of `desktoppet.exe`:

```
--rotation-seconds N   rotate every N seconds (testing)
--data-dir DIR         use DIR instead of %LOCALAPPDATA%\DesktopPet
--assets DIR           load characters from DIR
--version / --help
```

## Feature workflow

```bat
git checkout develop
git pull
git checkout -b feature/reminders
:: ...edit code in VS Code...
scripts\test.bat
scripts\run.bat
git add -A
git commit -m "Add reminders"
git push -u origin feature/reminders
:: open a pull request into develop on GitHub; CI builds and tests it
```

## Making a release

1. Merge `develop` into `main` when it's stable.
2. Bump the version in **`CMakeLists.txt`** (`project(DesktopPet VERSION 1.1.0)`).
   This is the only place the number lives.
3. Move the `[Unreleased]` notes in `CHANGELOG.md` under a new `[1.1.0]` heading.
4. Commit, tag and push:
   ```bat
   git commit -am "Release 1.1.0"
   git tag v1.1.0
   git push origin main --tags
   ```
5. GitHub Actions builds, tests and attaches
   `desktoppet-1.1.0-py3-none-win_amd64.whl` and
   `DesktopPet-1.1.0-windows-portable.zip` to a new GitHub Release.
   You can also build them locally with `scripts\package.bat`.
6. Share the wheel (or the release link) with colleagues.

Versioning follows [SemVer](https://semver.org): MAJOR for breaking changes,
MINOR for new features (1.1.0 better animations, 1.2.0 more To-Do features),
PATCH for fixes.

## Adding a character

1. Copy `assets\cats\cat_01` to e.g. `assets\cats\cat_04`.
2. Edit the five SVG layers (any vector editor, e.g. Inkscape; keep the
   200×200 viewBox and draw every layer in the same position):
   `tail.svg`, `body.svg`, `head.svg` (eye whites **empty**, because the app draws
   the irises and pupils), `head_blink.svg` and `sleep.svg`.
3. In `character.json`, set a new `id`, `name` and `order`. Adjust
   `eyes.centers` / `eyes.whiteRadii` if you moved the eyes, `pivots.tail`
   (where the tail joins the body) and `motion` (how fast the tail wags).
4. Run `scripts\test.bat`. The `Assets` test validates every character.

## Troubleshooting

* **"Qt not found"**: check `echo %QT_DIR%` points at the folder containing `bin\qmake.exe`.
* **"cl is not recognized"**: the scripts load MSVC automatically. If that
  fails, use *Developer Command Prompt for VS 2022*.
* **App won't start from the build folder**: Qt DLLs are found through
  `QT_DIR\bin`. `run.bat` and the VS Code launch config add it to `PATH`.
* **Logs**: `%LOCALAPPDATA%\DesktopPet\logs\desktoppet.log`.
