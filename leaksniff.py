#!/usr/bin/env python3
import os, subprocess, sys

PLATFORMS = {
    "darwin": ("detector.dylib", "DYLD_INSERT_LIBRARIES"),
    "linux": ("detector.so", "LD_PRELOAD"),
}

if len(sys.argv) < 2:
    sys.exit("Usage: leaksniff ./program [argumenty]")

if sys.platform not in PLATFORMS:
    sys.exit("OS not supported")

name, variable = PLATFORMS[sys.platform]
library = os.path.expanduser(f"~/.local/lib/{name}")

if not os.path.exists(library):
    sys.exit(f"{library} not found. Run install.py first")

env = os.environ.copy()

# Keep anything the user already injects; both loaders take a colon-separated list.
env[variable] = f"{library}:{env[variable]}" if env.get(variable) else library

sys.exit(subprocess.run(sys.argv[1:], env=env, check=False).returncode)
