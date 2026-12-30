#!/usr/bin/env python3
"""Builds the detector library and installs the `leaksniff` command."""

import os, shutil, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
BUILD = ROOT / "build"
SCRIPT = ROOT / "leaksniff.py"

PREFIX = Path.home() / ".local"
BIN = PREFIX / "bin"
COMMAND = BIN / "leaksniff"

LIBRARY_NAMES = {"darwin": "detector.dylib", "linux": "detector.so"}
CMAKE_HINTS = {
    "darwin": "brew install cmake",
    "linux": "your package manager (apt, dnf, pacman, ...)",
}

POSIX_PATH_LINE = 'export PATH="$HOME/.local/bin:$PATH"'
FISH_PATH_LINE = "fish_add_path $HOME/.local/bin"


def run(*args):
    print("$", *args)

    subprocess.run([str(a) for a in args], check=True)


def shell_config():
    """Returns the startup file of the user's login shell and the line that
    adds ~/.local/bin to PATH in that shell's syntax."""
    home = Path.home()
    shell = Path(os.environ.get("SHELL", "")).name

    if shell == "zsh":
        return home / ".zshrc", POSIX_PATH_LINE

    if shell == "bash":
        # macOS terminals start bash as a login shell, which skips ~/.bashrc.
        if sys.platform == "darwin":
            return home / ".bash_profile", POSIX_PATH_LINE

        return home / ".bashrc", POSIX_PATH_LINE

    if shell == "fish":
        return home / ".config" / "fish" / "config.fish", FISH_PATH_LINE

    return home / ".profile", POSIX_PATH_LINE


def add_to_path():
    """Adds ~/.local/bin to PATH in the shell's startup file. Returns that file
    if it changed, or None."""
    if str(BIN) in os.environ.get("PATH", "").split(os.pathsep):
        return None

    config, line = shell_config()

    text = config.read_text() if config.exists() else ""

    if line in text:
        return None

    config.parent.mkdir(parents=True, exist_ok=True)

    with config.open("a") as f:
        f.write(f"\n{line}\n")

    return config


def main():
    if sys.platform not in LIBRARY_NAMES:
        sys.exit("Unsupported platform")

    library = PREFIX / "lib" / LIBRARY_NAMES[sys.platform]

    if shutil.which("cmake") is None:
        sys.exit(f"cmake not found. Install it first with {CMAKE_HINTS[sys.platform]}")

    if not SCRIPT.exists():
        sys.exit(f"Missing file: {SCRIPT}")

    # Configure, build (this runs make) and copy the library to ~/.local/lib
    run("cmake", "-S", ROOT, "-B", BUILD)
    run("cmake", "--build", BUILD)
    run("cmake", "--install", BUILD, "--prefix", PREFIX)

    if not library.exists():
        sys.exit(f"{library} was not created. Is the CMake target named 'detector'?")

    # chmod +x leaksniff.py, then copy it as the `leaksniff` command
    SCRIPT.chmod(0o755)

    BIN.mkdir(parents=True, exist_ok=True)

    shutil.copy(SCRIPT, COMMAND)

    print(f"Installed: {COMMAND}")

    config = add_to_path()

    if config:
        print(f"Added {BIN} to PATH in {config}")

    print("Done. Open a new terminal and run: leaksniff ./program")


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as e:
        sys.exit(f"Command failed with exit code {e.returncode}")
