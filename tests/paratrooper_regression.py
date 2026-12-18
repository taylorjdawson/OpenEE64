"""Compile the complete shipping AoC ReleaseUnit against mocks. Requires clang++."""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

def main():
    if len(sys.argv) > 2:
        raise SystemExit("usage: python3 paratrooper_regression.py [EEUCBuilding.cpp]")
    src = Path(sys.argv[1] if len(sys.argv) == 2 else "src/Art of Conquest/Empire Earth/Units/EEUCBuilding.cpp")
    text = src.read_text()
    definitions = list(re.finditer(r"^void EEUCBuilding::ReleaseUnit\(EEComplexUnit\* inUnit\)\s*\{.*?^\}", text, re.M | re.S))
    if len(definitions) != 1:
        raise SystemExit(f"Expected one ReleaseUnit definition in {src}")
    definition = definitions[0]
    with tempfile.TemporaryDirectory(prefix="ee-release-") as tmp:
        binary = Path(tmp) / "check"
        body = Path(tmp) / "ReleaseUnit.inc"
        line = text.count("\n", 0, definition.start()) + 1
        body.write_text(f'#line {line} "{src.name}"\n' + definition.group() + "\n")
        subprocess.run([os.environ.get("CXX", "clang++"), "-std=c++17", "-O1", "-g",
                        "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined",
                        "-fno-omit-frame-pointer", "-fno-sanitize-recover=all", "-I", tmp,
                        str(Path(__file__).with_suffix(".cpp")), "-o", str(binary)], check=True)
        print(f"Testing {src}", flush=True)
        return subprocess.run([str(binary)]).returncode

if __name__ == "__main__":
    sys.exit(main())
