"""Start the bundled desktoppet executable.

Kept deliberately tiny: find the .exe next to this file and start it as an
independent process, so closing a terminal does not close the pet.
"""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path


def executable() -> Path:
    exe = "desktoppet.exe" if sys.platform == "win32" else "desktoppet"
    return Path(__file__).resolve().parent / "bin" / exe


def main(argv: list[str] | None = None) -> int:
    args = sys.argv[1:] if argv is None else argv
    exe = executable()
    if not exe.exists():
        sys.stderr.write(f"Desktop Pet executable not found: {exe}\n"
                         "Try reinstalling: py -m pip install --force-reinstall <wheel>\n")
        return 1

    if args and args[0] in ("--version", "--help", "-h", "-v"):
        # Let the app print to this terminal and wait for it.
        return subprocess.call([str(exe), *args])

    kwargs: dict = {"close_fds": True, "cwd": str(exe.parent)}
    if sys.platform == "win32":
        # Detach from the console so the pet keeps running on its own.
        kwargs["creationflags"] = subprocess.DETACHED_PROCESS | subprocess.CREATE_NEW_PROCESS_GROUP
    else:
        kwargs["start_new_session"] = True
    subprocess.Popen([str(exe), *args], **kwargs)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
