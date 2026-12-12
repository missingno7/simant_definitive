"""Exercise SDL texture upload, presentation and audio without a desktop."""
import os
import subprocess
import sys

assets = os.environ.get("SIMANT_ASSETS")
if not assets:
    sys.exit(77)
env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
           SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
subprocess.run([sys.argv[1], assets, "quick", "12345", "4"], check=True, env=env)
