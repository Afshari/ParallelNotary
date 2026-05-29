from setuptools import setup
import shutil
import platform
import os

# Copy the pre-built binary into the package
build_dir = os.path.join("..", "x64", "Release")

if platform.system() == "Windows":
    shutil.copy(os.path.join(build_dir, "parallelnotary.pyd"), "parallelnotary.pyd")
else:
    shutil.copy(os.path.join(build_dir, "parallelnotary.so"), "parallelnotary.so")

setup()