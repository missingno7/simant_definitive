"""Continuous frontend games. Invoke with the build's simant executable."""
from pathlib import Path
import os
import subprocess
import sys
import uuid

exe = Path(sys.argv[1]).resolve()
out = Path("build/frontend/remaining")
out.mkdir(parents=True, exist_ok=True)
env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy",
           SDL_RENDER_DRIVER="software")


def run(name, actions):
    script = out / (name + ".txt")
    script.write_text("display 1920 1080 100 en\n" + actions + "\n", encoding="ascii")
    subprocess.run([exe, "--script", script], env=env, check=True)


# Each lesson operation checks the engine number and the actual W30 list.
moves = {
    3: "aim 35 15\nkey G", 4: "aim 35 30\nkey G", 5: "cell 32 0",
    7: "cell 55 54", 8: "key Home", 9: "key panLeft", 10: "key Ctrl+M",
    12: "key Ctrl+E", 13: "cell 55 54", 14: "aim 55 54\nkey E",
    16: "aim 56 58\nkey E", 18: "cell 24 32", 19: "aim 32 3\nkey D",
    20: "cell 32 0", 21: "aim 27 46\nkey E", 22: "key Home\nkey D",
    24: "key 2", 26: "cell 28 34", 27: "key 0\ncell 35 33",
    30: "key X\ncell 34 32", 32: "key Ctrl+M", 33: "click yard",
    36: "click house", 38: "click patch\nkey Ctrl+8", 39: "key Ctrl+B",
    41: "click behaviormanual\nclick behavior", 42: "key Ctrl+M",
    46: f"click pop1\nshot {out}/population.png\ncancel", 47: "key Ctrl+C",
    49: "key Ctrl+E", 50: "key Home", 52: "key Ctrl+2", 54: "cell 24 32",
}
tutorial = ["click tutorial"]
# GiveLesson(43) issues 44 in the same poll.
for number in [*range(1, 43), *range(44, 57)]:
    tutorial.append(f"lesson {number}")
    if number in (11, 56):
        tutorial.append(f"shot {out}/lesson{number}.png")
    tutorial.extend(["activate", moves.get(number, "")])
tutorial.extend(["step 16", "desktop lesson 0", "report"])


def full_game():
    save = "REPLAY" + uuid.uuid4().hex[:8].upper()
    path = exe.parent / "Saves" / (save + ".ANT")
    if path.exists():
        raise FileExistsError(path)
    typed = "\n".join("key " + c for c in save)
    try:
        run("full", f"""click full
key Q
step 2
aim 34 5
key G
step 8
key F
wait 2800
shot {out}/founding.png
wait 20000
report
click yard
click manual
click patch
key Ctrl+C
click caste2
key Ctrl+E
key Ctrl+8
cell 61 32
step 40
report
aim 61 32
key E
step 1
aim 29 34
key W
step 36
report
key Ctrl+S
{typed}
click accept
click ok
step 620
report
remember
key Ctrl+L
click no
{typed}
click accept
desktop paused 1
key Shift+0
step 620
report
identical
key Ctrl+Y
click house
click strategic
click graphic
click mate
desktop flight 200
report
step 200
report
desktop queens 2
click place
right
activate
desktop placing 0
desktop queens 1
colony
shot {out}/placed.png
report""")
    finally:
        path.unlink(missing_ok=True)


def quick_game():
    run("quick", f"""click quick
key Ctrl+8
cell 55 54
step 40
aim 55 54
key E
step 1
aim 24 32
key W
step 31
key 1
step 1
expect 73 blackNest 32 1 food 1
aim 32 3
key D
step 5
cell 32 0
step 10
aim 78 25
key T
step 49
cell 121 32
step 60
report
aim 31 10
key T
battle 24
desktop plane 3
shot {out}/combat.png
report
wait 1100
desktop dialog 10030
shot {out}/fight-lost.png
ending 30000
decision
desktop win 0
shot {out}/result.png
report
click continue""")


def experiment():
    run("experiment", f"""click experimental
click tools
click barriers
click wall
desktop tool 1
remember
cell 64 34
changed
click tools
click excavate
click dig
click blackNest
desktop tool 2
remember
cell 31 12
changed
click surface
click tools
click addAnts
click black
desktop tool 3
remember
cell 65 34
changed
click tools
click antInfo
desktop tool 0
hold 65 34
desktop inspecting 1
shot {out}/inspect.png
cancel
click tools
click addFood
click scatter
desktop tool 4
remember
cell 55 33
changed
click tools
click dropTrails
click paintblackTrail
desktop tool 5
remember
cell 65 34
changed
click blackTrail
shot {out}/experiment.png
click blackTrail
click tools
click insecticide
click stream
desktop tool 6
remember
cell 65 34
changed
click tools
click returnAnt
step 20
report""")


if __name__ == "__main__":
    run("review", """click quick
click surface
ctrl 1
press 372 150
hover 384 360
release 384 360
ctrl 0
desktop mapSlot 4
click user0
desktop trails 1
cell 55 54
step 12
wait 60
shot build/frontend/remaining/trails.png
click alarm
shot build/frontend/remaining/trails-scent.png
click alarm
click user0
step 1100
key Ctrl+H
click series0
click series1
click series4
click series5
wait 60
shot build/frontend/remaining/history.png
press 1300 395
shot build/frontend/remaining/values.png
release 1300 395
key Ctrl+F
click ok
key Ctrl+B
click behaviormanual
shot build/frontend/remaining/pressed.png
wait 60
key Ctrl+T
focus 0
wait 10000
focus 1
cancel
key Ctrl+E
type JOKE
desktop dialog 10022
focus 0
wait 20000
focus 1
desktop dialog 10022
activate
desktop dialog 10024
activate
click tools
key Ctrl+F
click no
report""")
    quick_game()
    full_game()
    experiment()
    run("tutorial", "\n".join(tutorial))
