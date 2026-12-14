"""Run from the repository root with the script-mode executable as argv[1]."""

import os
from pathlib import Path
import subprocess
import sys


def capture(exe, width, height, scale):
    root = Path("build/frontend/views")
    root.mkdir(parents=True, exist_ok=True)

    def image(name):
        return root / f"edit-{name}-{width}.png"

    script = root / f"edit-map-experimental-{width}.txt"
    steps = [f"display {width} {height} {scale} en", "click quick",
             f"shot {image('nest')}", "click surface", f"shot {image('surface')}",
             "click redNest", f"shot {image('red')}"]
    planes = ("surface", "redNest", "blackNest")
    for visit in ("pan", "return"):
        for plane in planes:
            steps.append(f"click {plane}")
            if visit == "pan":
                steps.extend(["key panLeft" if plane == "redNest" else "key panRight",
                              "key panDown"])
            steps.append(f"shot {image(visit + '-' + plane)}")
    steps.extend(["click surface", "click tools", "click experimentMode",
                  "click tools", "click addAnts", f"shot {image('tools')}",
                  "click black", "cell 62 32", "click alarm", "click tools",
                  "click dropTrails", "click paintalarm", "cell 62 32",
                  "cell 62 32", "cell 64 32", "cell 66 34", f"shot {image('alarm')}",
                  "click alarm", "click mini", f"shot {image('locator')}", "cancel", "report"])
    script.write_text("\n".join(steps) + "\n", encoding="utf-8")
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy",
               SDL_RENDER_DRIVER="software")
    report = subprocess.check_output([exe, "--script", script], env=env, text=True)
    for plane in planes:
        if image("pan-" + plane).read_bytes() != image("return-" + plane).read_bytes():
            raise AssertionError(f"Lost {plane} view at {width}")
    print(width, report.strip())
    return report.split("hash ")[1].split()[0]


if __name__ == "__main__":
    sizes = ((1280, 720, 100), (1920, 1080, 100), (3840, 2160, 200))
    if len({capture(sys.argv[1], *size) for size in sizes}) != 1:
        raise AssertionError("Simulation state depends on display size")
