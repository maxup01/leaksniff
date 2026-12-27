#!/usr/bin/env python3
"""Builds the detector library and installs the `leaksniff` command."""

import os, shutil, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
BUILD = ROOT / "build"
SCRIPT = ROOT / "leaksniff.py"

PREFIX = Path.home() / ".local"
BIN = PREFIX / "bin"
LIBRARY = PREFIX / "lib" / "detector.dylib"
COMMAND = BIN / "leaksniff"

ZSHRC = Path.home() / ".zshrc"
PATH_LINE = 'export PATH="$HOME/.local/bin:$PATH"'


def run(*args):
    print("$", *args)

    subprocess.run([str(a) for a in args], check=True)


def add_to_path():
    """Adds ~/.local/bin to PATH in ~/.zshrc. Returns True if the file changed."""
    if str(BIN) in os.environ.get("PATH", "").split(os.pathsep):
        return False

    text = ZSHRC.read_text() if ZSHRC.exists() else ""

    if PATH_LINE in text:
        return False

    with ZSHRC.open("a") as f:
        f.write(f"\n{PATH_LINE}\n")

    return True


def main():
    if sys.platform != "darwin":
        sys.exit("Unsupported platform")

    if shutil.which("cmake") is None:
        sys.exit("cmake not found. Install it first, e.g. brew install cmake")

    if not SCRIPT.exists():
        sys.exit(f"Missing file: {SCRIPT}")

    # Configure, build (this runs make) and copy the library to ~/.local/lib
    run("cmake", "-S", ROOT, "-B", BUILD)
    run("cmake", "--build", BUILD)
    run("cmake", "--install", BUILD, "--prefix", PREFIX)

    if not LIBRARY.exists():
        sys.exit(f"{LIBRARY} was not created. Is the CMake target named 'detector'?")

    # chmod +x leaksniff.py, then copy it as the `leaksniff` command
    SCRIPT.chmod(0o755)

    BIN.mkdir(parents=True, exist_ok=True)

    shutil.copy(SCRIPT, COMMAND)

    print(f"Installed: {COMMAND}")

    if add_to_path():
        print(f"Added {BIN} to PATH in {ZSHRC}")

    print("Done. Open a new terminal and run: leaksniff ./program")


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as e:
        sys.exit(f"Command failed with exit code {e.returncode}")
