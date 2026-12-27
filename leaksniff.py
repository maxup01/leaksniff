#!/usr/bin/env python3
import os, subprocess, sys

if len(sys.argv) < 2:
    sys.exit("Usage: leaksniff ./program [argumenty]")

if sys.platform == "darwin":
    env = os.environ.copy()
    env["DYLD_INSERT_LIBRARIES"] = os.path.expanduser("~/.local/lib/detector.dylib")

    sys.exit(subprocess.run(sys.argv[1:], env=env).returncode)
else:
    sys.exit("OS not supported")
