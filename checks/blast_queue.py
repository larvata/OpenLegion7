"""Compare 0x45b5a0 through the command ring and the next 0x445930."""
from pathlib import Path
import struct
import sys
from objects import fixture
from probe import BASE
from tables import TableScenario, compare


class BlastQueue(TableScenario):
    source = "blast_queue.s"
    buffered_trace = (0x4000000, 192)

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        start = BASE + len(mapped)
        count = 0
        for last in (-1, 0, 6, 7, 14):
            for phase in range(8):
                for head, tail, queue, reduced, computer, own in (
                        (61, 61, 1, 0, 1, 0), (63, 63, 1, 1, 1, 0),
                        (19, 22, 1, 0, 1, 0), (0, 0, 0, 0, 1, 0),
                        (0, 0, 1, 0, 0, 0), (0, 0, 1, 0, 1, 1)):
                    count += 1
                    payload = bytearray(fixture(0, reduced, 5, own, 1, 1)[24:24+15*(224+1744)+1040])
                    # Unit 0 from the frame 4619 failure. It survives
                    # the submit and enters the low-HP branch on receipt.
                    struct.pack_into("<h", payload, 15*224+2, 3)
                    struct.pack_into("<ih", payload, 15*224+16, 350 << 16, 350)
                    payload[15*224+0x689] = 0
                    struct.pack_into("<I", payload, 15*(224+1744)+0x8c, phase)
                    mapped.extend(struct.pack("<I6h", count*239, head, tail, queue, reduced, computer, last))
                    mapped.extend(payload)
        struct.pack_into("<II", boot, 0x81000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "blast-queue", BlastQueue())
