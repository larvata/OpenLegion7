"""Compare the PCM delivered by SDL and the mixer ring at each waveOut callback."""
from pathlib import Path
import sys

from transition_audio import cases
from tables import compare


if __name__ == "__main__":
    for index in (map(int, sys.argv[3:]) if len(sys.argv) > 3 else range(len(cases))):
        compare(sys.argv[1], Path(sys.argv[2]), "window-audio", cases[index])
