import shutil
import platform
import os
from setuptools import setup

# Copy the pre-built binary into the package directory
build_dir = os.path.join(os.path.dirname(__file__), "..", "x64", "Release")

if platform.system() == "Windows":
    src = os.path.join(build_dir, "parallelnotary.pyd")
    dst = os.path.join(os.path.dirname(__file__), "parallelnotary.pyd")
else:
    src = os.path.join(build_dir, "parallelnotary.so")
    dst = os.path.join(os.path.dirname(__file__), "parallelnotary.so")

if os.path.exists(src):
    shutil.copy(src, dst)
else:
    print(f"WARNING: Binary not found at {src} -- build the project first")

setup()