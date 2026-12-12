"""Exercise a continuous tutorial and the device-free WAV sink."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import wave


def tutorial(app, path):
    script = Path(__file__).with_name("tutorial.json")
    snapshots = path / "tutorial.jsonl"
    output = subprocess.check_output([app, "--script", script, "--frames", "1",
                                      "--cadence", "1288", "--snapshot", snapshots], text=True)
    # GiveLesson uses 11108 for entering the red nest, 11110 for black.
    cards = [int(line.split()[3]) for line in output.splitlines() if line.startswith("picture ")]
    cards = [n for n in cards if 11000 <= n <= 11112]
    if cards != [*range(11000, 11110, 2), 11112]:
        raise ValueError(f"unexpected tutorial card sequence {cards}")
    sequence = []
    with snapshots.open("rb") as stream:
        for line in stream:
            game = json.loads(line)["game"]
            state = game["tutorial"]
            if game["type"] != 0:
                raise ValueError("left Tutorial")
            phase = (state["lesson"], state["given"])
            if not sequence or sequence[-1] != phase:
                sequence.append(phase)
    expected = [(n, given) for n in range(1, 57) for given in (0, 1)] + [(57, 0)]
    if sequence != expected:
        raise ValueError(f"unexpected tutorial transitions {sequence}")


def dump_audio(app, scenario, path):
    env = dict(os.environ, SDL_AUDIO_DRIVER="missing", SDL_AUDIODRIVER="missing")
    dumps = []
    for cadence in ("1", "0,0,5,0,2"):
        target = path / f"{cadence}.wav"
        subprocess.run([app, "--script", scenario, "--cadence", cadence,
                        "--dump-audio", target], check=True, env=env)
        dumps.append(target.read_bytes())
    if dumps[0] != dumps[1]:
        raise ValueError("audio dump depends on cadence")
    with wave.open(str(target), "rb") as wav:
        if wav.getparams()[:3] != (1, 1, 5576):
            raise ValueError(f"unexpected WAV format {wav.getparams()}")
        pcm = wav.readframes(wav.getnframes())
    if len(set(pcm)) < 2:
        raise ValueError("silent WAV")
    # Native mode 7 regression fingerprint, not a DOS recording. The hit
    # log includes YellowDialog, myBeginSound and the EndGameDialog song.
    # Cadence equality alone cannot catch the same dispatch error twice.
    digest = hashlib.sha256(pcm).hexdigest()
    if digest != "27a37b3fe6b48d68bfda7db2c0fdefa2bb76385a914fe72176baa4792e45de18":
        raise ValueError(f"player-queen-victory PCM changed: {digest}")

    # Whole WAV hashes from the previous native DAC. These catch reaping
    # expired voices inside animations or missing zero-tick pass boundaries,
    # either of which can change slot order on later equal-priority notes.
    for name, expected in {
        "full-loss": "cdb80cc0f2accc6c5fbfc47afb82a3a2164bfa1cc3e527ba470a50b1306ef498",
        "full-house": "50596a339fb968a72a48b1cd2699fb6a9f0a19df60d13aef6f84957dda115425",
        "save-before-combat": "4f607384d42a91cb76ff91452d7d1725334874a16f0339b7b17b23da2fc6bfb9",
    }.items():
        script = scenario.parent.parent / name / "scenario.json"
        subprocess.run([app, "--script", script, "--cadence", "1288",
                        "--dump-audio", target], check=True, env=env)
        if hashlib.sha256(target.read_bytes()).hexdigest() != expected:
            raise ValueError(f"{name} WAV changed")

    # YellowCommand requests different songs for five and ten recruits.
    # At the same tick myBeginSong replaces the earlier song before a
    # single sample is mixed. Reversing equal-tick dispatch must fail.
    def recruit(*counts):
        script = path / "recruits.json"
        script.write_text(json.dumps([dict(command="recruit", count=n, after_pass=0) for n in counts]))
        wav_path = path / "recruits.wav"
        subprocess.run([app, "--script", script, "--dump-audio", wav_path], check=True, env=env)
        return wav_path.read_bytes()

    five, ten = recruit(5), recruit(10)
    if five == ten or recruit(5, 10) != ten or recruit(10, 5) != five:
        raise ValueError("same-tick songs dispatched out of order")


def main(app):
    os.environ.update(SDL_VIDEO_DRIVER="dummy", SDL_VIDEODRIVER="dummy",
                      SDL_AUDIO_DRIVER="dummy", SDL_AUDIODRIVER="dummy")
    if not os.environ.get("SIMANT_ASSETS"):
        return 77
    with tempfile.TemporaryDirectory(dir=Path.cwd()) as temp:
        tutorial(app, Path(temp))
        if "SIMANT_SCENARIOS" not in os.environ:
            return 77
        scenario = Path(os.environ["SIMANT_SCENARIOS"]) / "player-queen-victory/scenario.json"
        dump_audio(app, scenario, Path(temp))
    return 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
