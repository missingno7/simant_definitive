"""Configure, build and test in one command: python tools/check.py [--build-dir DIR].

Finds CMake and Ninja on PATH or in a Visual Studio installation, uses the C++ compiler
CMake selects (set CXX to choose one), and fails on the first failing step.

Ninja stalls inside the Codex worker sandbox on Windows. There, pass
--generator "MinGW Makefiles" (mingw32-make must be on PATH).
"""
import argparse
import os
import pathlib
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent


def visual_studio_tool(relative):
    vswhere = pathlib.Path(os.environ.get("ProgramFiles(x86)", "")) / "Microsoft Visual Studio/Installer/vswhere.exe"
    if not vswhere.is_file():
        return None
    install = subprocess.run([str(vswhere), "-latest", "-property", "installationPath"],
                             capture_output=True, text=True).stdout.strip()
    tool = pathlib.Path(install) / "Common7/IDE/CommonExtensions/Microsoft/CMake" / relative
    return str(tool) if install and tool.is_file() else None


def find(name, relative):
    tool = shutil.which(name) or visual_studio_tool(relative)
    if not tool:
        sys.exit(f"check: cannot find {name} (not on PATH and not in a Visual Studio installation)")
    return tool


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--build-dir", default=str(ROOT / "build" / "check"))
    parser.add_argument("--generator", default="Ninja", help="CMake generator (default: Ninja)")
    args = parser.parse_args()

    cmake = find("cmake", "CMake/bin/cmake.exe")
    ctest = str(pathlib.Path(cmake).with_name("ctest" + pathlib.Path(cmake).suffix))
    configure = [cmake, "-S", str(ROOT), "-B", args.build_dir, "-G", args.generator, "-DCMAKE_BUILD_TYPE=Debug"]
    if args.generator == "Ninja":
        configure.append("-DCMAKE_MAKE_PROGRAM=" + find("ninja", "Ninja/ninja.exe"))

    # Tests against the original game files read them from SIMANT_ASSETS and are skipped
    # without it. The sibling simant_recon checkout holds them on the development machine.
    sibling = ROOT.parent / "simant_recon" / "assets"
    if "SIMANT_ASSETS" not in os.environ and sibling.is_dir():
        os.environ["SIMANT_ASSETS"] = str(sibling)
    print("check: original game files:", os.environ.get("SIMANT_ASSETS", "none (those tests are skipped)"), flush=True)

    steps = [
        configure,
        [cmake, "--build", args.build_dir],
        [ctest, "--test-dir", args.build_dir, "--output-on-failure"],
    ]
    for step in steps:
        result = subprocess.run(step)
        if result.returncode != 0:
            sys.exit(result.returncode)


if __name__ == "__main__":
    main()
