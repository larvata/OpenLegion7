"""Run the menu transition and SDL click preview in each selectable output mode."""
from pathlib import Path
import itertools
import os
import re
import subprocess
import sys
import tempfile
from probe import child

exe, app = (Path(arg).resolve() for arg in sys.argv[1:3])
with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    for name in ('sfx', 'anim', 'legion.exe'):
        (root / name).symlink_to(child(app, name))
    ini = child(app, 'siege.ini').read_bytes()
    for rate, mode in itertools.product((44000, 22050, 11025), range(8)):
        print(f"Wave mode {mode}, rate {rate}", flush=True)
        settings = re.sub(rb'(?im)^mixtype=\d+', f'mixtype={mode}'.encode(), ini)
        settings = re.sub(rb'(?im)^mixrate=\d+', f'mixrate={rate}'.encode(), settings)
        (root / 'Siege.ini').write_bytes(settings)
        subprocess.run([sys.executable, Path(__file__).with_name('xm.py'), exe, root,
                        '--menu-audio'], check=True)
        subprocess.run([exe, '--menu-click', root], check=True,
                       env={**os.environ, 'SDL_AUDIO_DRIVER': 'dummy'})
