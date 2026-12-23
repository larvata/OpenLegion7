"""Keep the timer, mixer and tracker live across the B10 victory."""
import os
from pathlib import Path
import sys

from play_loop import stage_audio
from tables import compare
from victory_loop import VictoryLoop


class VictoryAudio(VictoryLoop):
    source = "victory_audio.s"
    buffered_trace = (0xb000000, 3008)
    wave_output = True

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        stage_audio(app, boot, mapped, self.song)


if __name__ == "__main__":
    os.environ.update(SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    compare(sys.argv[1], Path(sys.argv[2]), "victory-audio", VictoryAudio(0))
