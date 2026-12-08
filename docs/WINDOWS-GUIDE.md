# Desktop Pet on your Windows PC: step-by-step guide

There are two ways to get the pet running:

| | Route A: download the ready-made app | Route B: build it yourself |
|---|---|---|
| Time | About 5 minutes | About 45 minutes the first time, mostly installing tools |
| You need | A browser (plus Python, if you want the pip install) | Git, Python, Visual Studio Build Tools, CMake, Qt |
| Use it for | Using the pet, giving it to colleagues | Changing the code, making new versions |

Start with **Route A** to see the pet running today. Do **Route B** when you want to develop.

All commands go in **Command Prompt**. Press `Win`, type `cmd`, and press Enter.
Lines starting with `>` show what you should see. Don't type them.

---

## Route A: download the ready-made app (no compiler needed)

GitHub Actions builds the app automatically every time code is pushed.

### A1. Download the build

1. Open <https://github.com/Vijay-Ananth-S/DesktopPet/actions> while signed in to GitHub.
2. Click the newest run with a **green tick ✔** (for example *"Remember shown reminders across restarts"*).
3. Scroll to the bottom, to **Artifacts**, and click **desktoppet-windows**. A file
   `desktoppet-windows.zip` (about 75 MB) downloads.
4. Right-click it, choose **Extract All…**, then **Extract**. Inside you'll find:
   ```
   desktoppet-1.2.0-py3-none-win_amd64.whl     ← for the pip install (A3)
   DesktopPet-1.2.0-windows-portable.zip       ← no Python needed (A2)
   ```

> If you published a Release (Releases → v1.2.0), the same two files are attached there too.

### A2. Easiest: the portable version (no Python needed)

1. Extract `DesktopPet-1.2.0-windows-portable.zip` to a folder of its own, for example
   `C:\Apps\DesktopPet`. Avoid OneDrive folders.
2. Double-click **`desktoppet.exe`**.
3. **Windows may show "Windows protected your PC".** The app isn't code-signed, which is
   normal for home-made software. Click **More info**, then **Run anyway**. Windows only asks once.
4. The pet appears in the **bottom-right corner**, says *Good morning/afternoon/evening*,
   and a paw icon appears in the system tray (bottom-right, maybe under `^`).

To start it automatically when you log in:
1. Right-click `desktoppet.exe`, then **Show more options**, then **Create shortcut**.
2. Press `Win + R`, type `shell:startup`, and press Enter.
3. Move the shortcut into the folder that opens.

### A3. Alternative: install with pip (how colleagues install it)

1. You need Python 3.9+ (64-bit). Check with:
   ```bat
   py --version
   ```
   > Python 3.12.x

   If you see *"'py' is not recognized"*, install Python first: `winget install Python.Python.3.12`, then open a **new** Command Prompt.
2. Go to the extracted folder and install:
   ```bat
   cd %USERPROFILE%\Downloads\desktoppet-windows
   py -m pip install desktoppet-1.2.0-py3-none-win_amd64.whl
   ```
   > Successfully installed desktoppet-1.2.0
3. Start it:
   ```bat
   desktoppet
   ```
   If you see *"'desktoppet' is not recognized"*, Python's Scripts folder isn't on PATH.
   Use `py -m desktoppet` instead, which does the same thing.
4. To start it automatically when you log in: press `Win + R`, type `shell:startup`, and press Enter.
   In that folder, right-click, then **New**, then **Shortcut**. Enter `pyw -m desktoppet` and name it *Desktop Pet*.

Upgrading later (your notes are kept):
```bat
py -m pip install --upgrade desktoppet-1.3.0-py3-none-win_amd64.whl
```

---

## Route B: build it yourself from GitHub

### B1. Install the tools (one time, about 30 minutes)

Open Command Prompt **as administrator**: press `Win`, type `cmd`, then **Run as administrator**.
Then run these one at a time. `winget` is built into Windows 10/11.

```bat
winget install --id Git.Git -e
winget install --id Python.Python.3.12 -e
winget install --id Kitware.CMake -e
winget install --id Ninja-build.Ninja -e
winget install --id Microsoft.VisualStudio.2022.BuildTools -e --override "--wait --passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
```

* The last one installs the Microsoft C++ compiler (MSVC). It downloads about 2-3 GB
  and shows a Visual Studio Installer window. Let it finish.
* VS Code: `winget install --id Microsoft.VisualStudioCode -e` (optional, for editing).

**Close Command Prompt and open a new normal one** so the new programs are found. Check:

```bat
git --version
py --version
cmake --version
ninja --version
```
> git version 2.x / Python 3.12.x / cmake version 3.x / 1.x

### B2. Install Qt 6.8.3 (one time, about 10 minutes, no Qt account needed)

We use `aqtinstall`, the same tool the GitHub build uses:

```bat
py -m pip install aqtinstall
py -m aqt install-qt windows desktop 6.8.3 win64_msvc2022_64 -O C:\Qt
```
> INFO: Finished installation  
> INFO: Time elapsed: ...

Now tell the build scripts where Qt is. This is permanent, for your user account:

```bat
setx QT_DIR C:\Qt\6.8.3\msvc2022_64
```
> SUCCESS: Specified value was saved.

**Close and reopen Command Prompt.** Check:
```bat
echo %QT_DIR%
dir %QT_DIR%\bin\qmake.exe
```
> C:\Qt\6.8.3\msvc2022_64  
> ... qmake.exe

### B3. Get the code from GitHub

Use a short folder outside OneDrive. OneDrive tries to sync the large build folders.

```bat
mkdir C:\dev
cd C:\dev
git clone https://github.com/Vijay-Ananth-S/DesktopPet.git
cd DesktopPet
```

The repository is private, so the first time a **browser window opens asking you to sign in
to GitHub** (Git Credential Manager). Sign in as *Vijay-Ananth-S* and authorise. Then you'll see:
> Cloning into 'DesktopPet'... done.

Also tell Git who you are, once:
```bat
git config --global user.name "Vijay Ananth S"
git config --global user.email "Vijay-Ananth-S@users.noreply.github.com"
```

> You already have a copy at `Desktop\DesktopPet`. It's the same code, but it isn't
> connected to GitHub and lives in OneDrive. Use the fresh clone in `C:\dev\DesktopPet` from now on.

### B4. Build

```bat
scripts\build.bat
```

What happens:
1. It finds Qt and loads the Visual Studio compiler automatically.
2. CMake configures the project. **The first time, it downloads SQLite and GoogleTest**,
   which takes about 1 minute.
3. It compiles about 30 files.

The last lines should be:
> [xx/xx] Linking CXX executable desktoppet.exe  
> Copying character assets  
> Built: build\windows-release\desktoppet.exe

### B5. Run the tests

```bat
scripts\test.bat
```
> 100% tests passed, 0 tests failed out of 51

### B6. Try the pet (developer mode)

```bat
scripts\run.bat
```

The pet appears in the bottom-right corner. In developer mode:
* **characters change every 10 seconds** instead of 5 minutes, so you can check the fade, and
* notes go to a **temporary folder** (`%TEMP%\DesktopPetDev`), so your real notes are never touched.

Things to try:
* Tap once to open notes and tasks. Type a few lines, and each becomes a task.
* Type `Test reminder @HH:MM` using the next minute (e.g. `@14:31`), then wait.
* Tick a task to see the celebration. Rub the mouse over the pet to pet it.
* Tap twice to sleep or wake it. Right-click for the menu. Tap three times to quit.

### B7. Install it for everyday use

Make the installable files:
```bat
scripts\package.bat
```
> Successfully built desktoppet-1.2.0-py3-none-win_amd64.whl  
> Done:  
> DesktopPet-1.2.0-windows-portable.zip  
> desktoppet-1.2.0-py3-none-win_amd64.whl

Install and start it (the same as Route A3):
```bat
py -m pip install dist\desktoppet-1.2.0-py3-none-win_amd64.whl
desktoppet
```

Your real notes are stored in `%LOCALAPPDATA%\DesktopPet\`, which you can also open from the pet's
right-click menu with **Open data folder**.

### B7b. One click: `build_code.bat`

Instead of B4 to B7 you can run a single file from the project folder:
```bat
build_code.bat
```
It does everything in order and stops with a clear message if something is missing:

1. **Checks your tools**: Python 3.9+, Qt, a C++ compiler, CMake and Ninja.
   Anything missing is listed with the command that installs it. The compiler can be
   **Visual Studio (MSVC)** or the free **MinGW (GCC)**; it picks whichever Qt kit you have
   in `C:\Qt` (MSVC first if both work).
2. **Builds** the app (Release).
3. **Runs the 51 unit tests**. No wheel is made if one fails.
4. **Makes the wheel** in the `output\` folder (old wheels there are deleted first).
5. **Prints the full path** of the new `.whl` and the command to install it:
> SUCCESS  -  your new wheel is ready  (xx MB)  
> C:\dev\DesktopPet\output\desktoppet-1.2.0-py3-none-win_amd64.whl  
> py -3 -m pip install --upgrade --force-reinstall "C:\dev\DesktopPet\output\desktoppet-1.2.0-py3-none-win_amd64.whl"

Options:

| Command | What it does |
|---|---|
| `build_code.bat` | Check, build, test, make the wheel |
| `build_code.bat --skip-tests` | The same without the tests (faster) |
| `build_code.bat --install` | Also installs the new wheel with pip at the end |
| `build_code.bat --setup` | First downloads Qt 6.8.3 for MinGW and the matching MinGW 13.1 compiler into `C:\Qt` (plus CMake and Ninja if missing). Needed once, about 1.5 GB |
| `build_code.bat --mingw` / `--msvc` | Choose the compiler yourself |

**Using MinGW instead of Visual Studio.** If you don't have Visual Studio, you don't need the
Qt installer or B1/B2 at all. Install Python and Git, then run once:
```bat
build_code.bat --setup
```
It downloads Qt and its own MinGW into `C:\Qt` (your other MinGW is left alone, because Qt only
works reliably with the GCC it was built with), then builds the wheel. After that, plain
`build_code.bat` is enough. The MinGW wheel contains the GCC runtime DLLs, so it installs and
runs like the Visual Studio one.

You can also double-click `build_code.bat` in Explorer; the window waits for a key at the end so
you can read the result. Quit a running pet (3 taps) before `--install`, because Windows can't
replace files that are in use. The `output\` folder is ignored by Git.

### B8. Work in VS Code

1. Run `code C:\dev\DesktopPet`, or use File, then Open Folder.
2. Accept **"Install recommended extensions"** (C/C++, CMake Tools).
3. When CMake Tools asks for a **configure preset**, choose **Windows Debug (MSVC + Qt)**.
4. Press **F7** to build and **F5** to start with the debugger (10-second rotation, temp data).
5. Press **Ctrl+Shift+B** to run `build_code.bat` and get a fresh wheel in `output\`. The output
   appears in the Terminal panel. Other choices are under Terminal, then **Run Task...**:
   "Build wheel, skip tests", "Build wheel and install it" and "Run pet (dev build)".
6. If you accept the recommended **Tasks** extension (actboy168.tasks), the status bar also gets
   **Build .whl** and **Run pet** buttons. The status bar's own **Build** button belongs to CMake
   Tools: it only compiles `desktoppet.exe` and does not make a wheel.

### B9. Making a change and releasing it

```bat
git checkout develop
git pull
git checkout -b feature/my-change
:: ...edit code...
scripts\test.bat
scripts\run.bat
git add -A
git commit -m "Describe the change"
git push -u origin feature/my-change
```
Then open a Pull Request on GitHub into `develop`. GitHub builds and tests it on Windows.

To release a new version:
1. Change `project(DesktopPet VERSION 1.2.0 …)` in `CMakeLists.txt` to `1.3.0`.
2. Add notes to `CHANGELOG.md`.
3. Merge into `main`.
4. On GitHub, go to **Releases**, then **Draft a new release**, create tag `v1.3.0`, and **Publish**.

GitHub builds the `.whl` and portable zip and attaches them to the release. Then:
```bat
py -m pip install --upgrade desktoppet-1.3.0-py3-none-win_amd64.whl
```

---

## Troubleshooting

| Problem | Fix |
|---|---|
| `Qt was not found` from `build_code.bat` | Run `build_code.bat --setup` (MinGW), or set `QT_DIR` to your Qt kit folder, e.g. `set QT_DIR=C:\Qt\6.8.3\mingw_64`. |
| `[ERROR] Qt not found at "C:\Qt\6.8.3\msvc2022_64"` | Run step B2 again. Check `echo %QT_DIR%`, and open a new Command Prompt after `setx`. |
| `[ERROR] Visual Studio 2022 Build Tools not found` | Run the last `winget` command in B1 again, and make sure it finished. |
| `'cmake' is not recognized` | Open a new Command Prompt. If that doesn't help, run `winget install Kitware.CMake` again. |
| CMake error downloading SQLite / googletest | Check your internet connection or proxy, delete the `build` folder, and run `scripts\build.bat` again. |
| `desktoppet.exe - System Error: Qt6Core.dll was not found` | You started the exe from `build\` directly. Use `scripts\run.bat`, which adds Qt to PATH, or install the wheel. |
| "Desktop Pet is already running" | It's running already. Look for the paw icon in the tray, right-click it, and choose **Quit Desktop Pet**. |
| "Windows protected your PC" | Click **More info**, then **Run anyway**. The app isn't code-signed. |
| `'desktoppet' is not recognized` | Use `py -m desktoppet`. |
| Pet disappeared off-screen | Right-click the tray icon and choose **Quit**. Delete `petPosition` from `%LOCALAPPDATA%\DesktopPet\settings.json` and start again. |
| Something else | Look at `%LOCALAPPDATA%\DesktopPet\logs\desktoppet.log` and send me the last lines. |
