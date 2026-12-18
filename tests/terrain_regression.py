"""Exercise the shipping AoC cliff loader and tile passes without game assets or a live renderer."""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile


def extract(path, pattern):
    source = path.read_text()
    matches = list(re.finditer(pattern, source, re.M | re.S))
    if len(matches) != 1:
        raise SystemExit(f"Expected one match for {pattern} in {path}")
    match = matches[0]
    line = source.count("\n", 0, match.start()) + 1
    return f'#line {line} "{path.name}"\n{match.group()}\n'


def main():
    if len(sys.argv) > 2:
        raise SystemExit("usage: python3 terrain_regression.py [AoC source root or native/Mod/texts]")
    root = Path(sys.argv[1] if len(sys.argv) == 2 else "src/Art of Conquest")
    graphics = root / "Empire Earth/Graphics Thread"
    render = graphics / "EERenderObject.cpp"
    terrain = root / "Low-Level Engine/Graphics Engine/GETerrainMesh.cpp"
    scene = extract(graphics / "EEROTerrain.cpp", r"^void EEROTerrain::RenderScene\(\)\s*\{.*?^\}")
    if not 0 <= scene.find("EEPrepareSpaceCliffTextures(") < scene.find("gRasterizer->Draw("):
        raise SystemExit("AoC RenderScene must prepare the mesh before drawing it")
    with tempfile.TemporaryDirectory(prefix="ee-terrain-") as tmp:
        binary = Path(tmp) / "check"
        body = Path(tmp) / "Terrain.inc"
        body.write_text(
            extract(render, r"^static const char\* sCliffTextures\[13\] = \{.*?^\};")
            + extract(render, r"^void EEPrepareSpaceCliffTextures\(GETerrainMesh& inMesh\)\s*\{.*?^\}")
            + extract(terrain, r"^static const long sCornerTiles\[4\].*?^\};")
            + extract(terrain, r"^struct GETMTileLayer \{.*?^\};")
            + extract(terrain, r"^unsigned long GETerrainMesh::GetTilePasses\([^;]*?\)\s*\{.*?^\}")
        )
        subprocess.run([os.environ.get("CXX", "clang++"), "-std=c++17", "-O1", "-g",
                        "-Wall", "-Wextra", "-Werror", "-Wno-missing-field-initializers", "-Wno-missing-braces",
                        "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
                        "-fno-sanitize-recover=all", "-I", tmp,
                        str(Path(__file__).with_suffix(".cpp")), "-o", str(binary)], check=True)
        for index in range(-1, 13):
            subprocess.run([str(binary), str(index)], check=True)
    print(f"PASS {root}: shoreline, fallback, cache reuse and 13 load failure positions")


if __name__ == "__main__":
    main()
