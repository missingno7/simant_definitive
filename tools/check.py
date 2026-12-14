"""Configure, build and test in one command: python tools/check.py [--build-dir DIR].

Finds CMake and Ninja on PATH or in a Visual Studio installation, uses the C++ compiler
CMake selects (set CXX to choose one), and fails on the first failing step.

Ninja stalls inside the Codex worker sandbox on Windows. There, pass
--generator "MinGW Makefiles" (mingw32-make must be on PATH).
"""
import argparse
import os
import pathlib
import re
import shutil
import subprocess
import sys

TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|R"(\w*)\(.*?\)\1"|"(?:\\.|[^"\\])*"|'
                   r"'(?:\\.|[^'\\])*'|\w+|::|->|\S", re.S)

ROOT = pathlib.Path(__file__).resolve().parent.parent


# MSVC 19.50 can omit the runtime arm's store when the other arm explicitly
# calls Num's consteval constructor. Two simple literal arms have no such path.
# Match whole tokens. Conservatively include casts and nonliteral arguments,
# whose types a source check cannot determine.
NUM_TYPE = r"(?:[iu](?:8|16|32)|Num < [^<>]+ >)"
LITERAL = r"\{ (?:- )?[0-9]\w* \}"
NUM_ARM = re.compile(
    rf"\? (?P<pair>{NUM_TYPE}) {LITERAL} : (?P=pair) {LITERAL}" r"(?= [),;\]}:]|$)|"
    r"(?<!:)[?:] (?:\( )*(?:static_cast < )?(?:const )?(?::: )?(?:simant :: )?"
    + NUM_TYPE + r" (?:const )?(?:> )?[({)]"
)


def unsafe_num_arms(source):
    if "?" not in source:
        return
    tokens = [m for m in TOKEN.finditer(source) if not m[0].startswith(("//", "/*"))]
    code = " ".join("_" if m[0].startswith(("'", '"', 'R"')) else m[0] for m in tokens)
    for arm in NUM_ARM.finditer(code):
        if arm["pair"]:
            continue
        # Only separators contain spaces. Map the offending token back to its line.
        token = tokens[code.count(" ", 0, arm.start())]
        yield source.count("\n", 0, token.start()) + 1


def check_num_arms():
    errors = []
    for folder in ("core", "engine", "import", "render", "audio", "resources", "tests"):
        for path in sorted((ROOT / folder).rglob("*")):
            if path.suffix in (".cpp", ".hpp", ".h", ".cc"):
                for line in unsafe_num_arms(path.read_text(encoding="utf-8")):
                    errors.append(f"{path.relative_to(ROOT)}:{line}: Num constructor in ?: arm "
                                  "(MSVC 19.50 miscompile). Use a named constant or an if.")
    if errors:
        sys.exit("\n".join(errors))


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

    check_num_arms()
    cmake = find("cmake", "CMake/bin/cmake.exe")
    ctest = str(pathlib.Path(cmake).with_name("ctest" + pathlib.Path(cmake).suffix))
    configure = [cmake, "-S", str(ROOT), "-B", args.build_dir, "-G", args.generator, "-DCMAKE_BUILD_TYPE=Debug"]
    if args.generator == "Ninja":
        configure.append("-DCMAKE_MAKE_PROGRAM=" + find("ninja", "Ninja/ninja.exe"))

    # Tests against the original game files read them from SIMANT_ASSETS and are skipped
    # without it. The sibling simant_recon checkout holds them on the development machine.
    sibling = ROOT.parent / "simant_recon" / "assets"
    if not sibling.is_dir():
        sibling = pathlib.Path("D:/Prog/simant_recon/assets")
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
