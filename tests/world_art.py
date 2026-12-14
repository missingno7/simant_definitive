"""Check world_art.cpp against independent HCEGANT and DOS compositor hashes."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys


# simant_recon/evidence/semantic/content/catalogue.json, records[].raster.sha256
BANKS = {
    9: "a63efdcc9931373e3cd2ea27add3e7261fcebecb8bcb59f74a9c4bb96531c5b7",
    10: "07b09f333f0497fc69a8c07ab1ba195192c26f112c245be2b35fd4b3dd3c1d6b",
    13: "1508245ab1282c4dfe409754c4877522fdf427504905ebb9d8f8e87b5237356c",
    14: "81523ed8a325a19ab02f452dc847d40eb82fad1f156a3efe1db04f788bf0680a",
    15: "714587684cbb2cf8c46633ed4059113641e1cb5024978829def6d3bae4af67d8",
    16: "5bb90fa025544597460801c4aa5851f6fd39c618d5fe7f23e1997ff56428400b",
    17: "e6da2b666f4a8f13d77b2bc13e15218576fbb418448f5cf692aed77eda114649",
    18: "c615e6a4cce81c8af780ac61b3440c5299ec1bc89e69ecc0ba1d9d7ad7daa424",
    19: "fd24714f2f71471068121402b42ad244929bf7275b66e3e88b0d9a4ae64fee31",
    20: "79bc14093efe73df5e4910dde24f6b1a739ffb198d35ec905f689ed327c55a78",
}

# render.py Original.tile in screen order. Original.spider stages compact Life,
# so use sprite() over the same 7x7 arrangement with full EMS Life instead.
# All RGBA hashes use the mode 8 DAC expansion from Check.save.
NEST = "377992434c036c50b2755c4e9bd327cfaa826eda4ebfe81f7c25e0f220084d84"
POSES = [
    ("yard", 256*256, "ebf938bd9cc8137e551550406bc19b69465da0682d254e3237403dd153a8b502"),
    ("house", 256*256, "64b4c85d657ca45f3a76674429fabc019c936c69294645abe6850b6de364fa86"),
    ("surface", 128*720, "7223848e470218a05e5efd3a8f926774333d056d7d26b8408ea68a5939a5ec68"),
    ("black nest", 128*720, NEST),
    ("red nest", 128*720, NEST),
    ("spider", 260*112*112, "a12d1a4441c6fe11c29254712e4800885b017924652744be5a79dbe6e354b87e"),
]

# SHA-256 prefix of the save -> SHA-256 of surface, black and red RGBA.
# DoLoadInitializations from the save ranges, Original.tile plus sprite at tick zero.
SAVES = {
    "0269800051a9": "69c7a6838bf156a0f23077d8ecc77cf0ea699b91380c2a3b30b4859be6669490",
    "198a5c6a6b30": "2912815fbdb416e05610a682b05f5cceb3d9ffb353b49db81f1cf7a56e66767b",
    "578d8293a872": "3dab60b0a2c6415821abf6cda9a7b1482eb79a40b5b52e87d2ee3527bc485a12",
    "58656a5476d6": "551bfb86ff1c2d2cadcd1ea412d2b16dcd89c52eeb00db8e5e31370134f0f24d",
    "7241255eb756": "2e751213796ca7a3f953e44473d3e54ae03ab98570d20a1d78bdcb45300167e8",
    "849124269eab": "5a3430dcbbfe5a02d344adad11ba28f9678e3ce2fc17236c8e7ea9c3c1fd4796",
    "e9ce54da31ac": "c015ebdd27e358db34cf6ed4485b80b8081c1f939da949385c3ed4d3caa91b16",
    "f617c98bc759": "622956377d0370c5d47b89e339b1a8fdcc8613c1a7fbb52e1c5170096dd42a8c",
}


def check(name, data, expected):
    digest = hashlib.sha256(data).hexdigest()
    if digest != expected:
        raise ValueError(f"{name} expected {expected}, got {digest}")


def main():
    directory = os.getenv("SIMANT_ASSETS")
    if not directory:
        print("SKIP world artwork, set SIMANT_ASSETS")
        return 77

    def run(case):
        return subprocess.check_output([sys.argv[1], directory, case])

    data = run("banks")
    for bank, expected in BANKS.items():
        size = 32768 if bank < 13 else 24576 if bank < 15 else 20480
        check(f"HCEGANT bank {bank}", data[:size], expected)
        data = data[size:]
    if data:
        raise ValueError("Unexpected trailing tile data")
    data = run("poses")
    for name, count, expected in POSES:
        check(name, data[:count*4], expected)
        data = data[count*4:]
    if data:
        raise ValueError("Unexpected trailing pose data")
    print("10 banks, 512 terrain tiles, 3 Life sheets and 260 spider poses passed")
    saves = os.getenv("SIMANT_DOS_SAVES")
    if not saves:
        print("SKIP original world planes, set SIMANT_DOS_SAVES")
        return 0
    count = 0
    for path in Path(saves).glob("*.ANT"):
        key = hashlib.sha256(path.read_bytes()).hexdigest()[:12]
        if key in SAVES:
            check(path.name, run(path), SAVES[key])
            count += 1
    print(f"{count*3} complete planes checked" if count else "SKIP no matching reference saves")
    return 0


if __name__ == "__main__":
    sys.exit(main())
