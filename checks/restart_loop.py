"""Run the end of G11, its caller's restart branch and the next G11."""
from pathlib import Path
import sys
from live_loop import LiveScenario
from tables import compare


class RestartLoop(LiveScenario):
    source = "restart_loop.s"
    frames = 120


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "restart-loop", RestartLoop())
