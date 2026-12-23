"""Run the state CRC at 0x435fb0 on hashed memory."""
from pathlib import Path
import sys
from tables import compare


class ChecksumScenario:
    source = "state_checksum.s"

    def prepare(self, app, boot, mapped):
        pass


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "state-checksum", ChecksumScenario())
