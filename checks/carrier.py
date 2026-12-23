"""Run the two original callbacks responsible for transport and ore deliveries."""
from pathlib import Path
import struct
import sys
from probe import BASE
from tables import compare


class Carrier:
    source = "carrier.s"
    buffered_trace = (0x4000000, 320)

    def prepare(self, app, boot, mapped):
        start = BASE + len(mapped)
        count = 0

        def case(kind=1, order=0, *, resume=1, route=0, dx=0, dy=0, angle=32,
                 facing=32, dt=3, altitude=0x4000, fraction=0x1300, wait=21, cargo=0,
                 active=1, other=-1, other_active=1, target=None, passengers=4, delay=1,
                 mode=1, host=1, frame=3, phase=3, mine=1000, stored=0, busy=0,
                 paused=0, variant=0, x=1552, y=1216, base=1, owner=1):
            nonlocal count
            count += 1
            if target is None:
                target = 1 if order in (13,14) else 2 if order == 10 else 0 if order in (11,12) else -1
            mapped.extend(struct.pack("<I6H", frame, phase, dt, delay, mode, host, count))
            for i in range(6):
                u = bytearray(1744)
                struct.pack_into("<hh", u, 0, 1, 1 if i == 0 else 3+i)
                struct.pack_into("<h", u, 12, other_active if i == 0 else 1)
                struct.pack_into("<h", u, 0x46, other if i == 0 else -1)
                if i == 3:
                    for off, val in ((2,kind),(0x40,x+dx),(0x42,y+dy),(0x44,facing),(0x46,target),
                                     (0x48,-1),(0x62,order),(0x64,resume),(0x66,route),(0x6e,1),(0x90,12),
                                     (0x92,128),(0xa0,-1),(0xa8,wait),(0xc4,cargo),(0xd4,3),(0xd6,2),
                                     (0xd8,1),(0xde,51),(0xe0,38),(0xe2,49),(0xe4,38),(0xf8,0),
                                     (0xfa,49),(0x352,38),(0xfc,50),(0x354,38),(0x5aa,2)):
                        struct.pack_into("<h", u, off, val)
                    for n, idx in enumerate((0,1,4,5)):
                        struct.pack_into("<h", u, 0xb2+2*n, idx if n < passengers else -1)
                    for off, val in ((0x10,85<<16), (24,(x<<16)+121), (28,(y<<16)+319),
                                     (0x2c,0x2000),(0x30,-0x3000),(0x34,(angle<<16)+fraction),
                                     (0x38,altitude),(0x648,78),(0x64c,99),
                                     (0xc8,0x457740 if kind == 22 else 0x452f30)):
                        struct.pack_into("<I", u, off, val & 0xffffffff)
                mapped.extend(u)
            for j, typ in enumerate((3,4,20,4,3)):
                b = bytearray(224)
                for at, v in ((0,owner),(4,typ),(8,base if j==2 else active),(0x10,variant),
                              (0x18,30+7*j),(0x1c,44+j),(0x20,4),(0x24,2),(0x68,paused if j==1 else 0),
                              (0x6c,busy if j==1 else 0),(0xa0,mine if typ==3 else stored if j==1 else 0)):
                    struct.pack_into("<i", b, at, v)
                mapped.extend(b)

        for kind in (0,1,22):
            for order in range(16):
                for dt in (0,1,7):
                    case(kind,order,dt=dt,dx=135,dy=-52,altitude=0x78000,route=1)
                    case(kind,order,dt=dt,dx=1,dy=2,resume=7,altitude=0x7fff,route=5)
        for kind,order in ((22,1),(0,10),(0,11),(0,13)):
            for angle in range(64):
                for dist in (3,96):
                    case(kind,order,dt=7,dx=dist,dy=angle%7-3,angle=angle,altitude=0x6ff10)
            for altitude in (0,1,0x10000,0x40000,0x5ffff,0x60000):
                for dt in (0,1,4,7):
                    case(kind,order,dt=dt,dx=66,altitude=altitude)
        for kind in (0,1):
            for order in (11,12,13,14):
                for target in (-1,0):
                    case(kind,order,target=target,active=0)
                for dist in (-64,-63,-4,-3,0,3,4,63,64,127):
                    for route in (0,5,6):
                        case(kind,order,route=route,dx=dist,dy=-dist,altitude=0x70000)
                for angle in range(0,64,3):
                    for altitude in (0x4000,0x4001,0x71100):
                        case(kind,order,angle=angle,facing=(angle-1)&63,dx=1,dy=-2,altitude=altitude)
            case(kind,0,host=0)
            for frame in (2,3):
                for phase in (2,3):
                    case(kind,0,cargo=900,phase=phase,frame=frame)
                    case(kind,10,phase=phase,frame=frame)
                    case(kind,12,phase=phase,frame=frame)
            for variant in (0,1):
                for other in (-1,0,1):
                    for active in (0,1):
                        for n in (0,1):
                            case(kind,0,cargo=900,variant=variant,other=other,other_active=active,delay=n)
                            case(kind,10,variant=variant,other=other,other_active=active,delay=n)
                            case(kind,12,variant=variant,other=other,other_active=active,delay=n)
            for stock in (0,999,1000,1001,2000,2001,3000):
                for order in (0,10,12,14):
                    case(kind,order,stored=stock,mine=stock,cargo=456)
            for order in (0,10,11,12,13,14):
                for phase in (2,3):
                    for wait in (0,19,20):
                        case(kind,order,phase=phase,frame=phase,wait=wait,busy=1,cargo=300)
                        case(kind,order,phase=phase,frame=phase,wait=wait,paused=1,host=0)
            for mode in (0,1):
                for pos in (1024,2048,2060):
                    case(kind,10,base=mode,x=pos,resume=0)
                    case(kind,10,base=mode,x=pos,owner=2)
            for route in (1,5,6):
                case(kind,11,route=route,dx=128,delay=0)
        for passengers in range(5):
            for order in range(3):
                for altitude in (1,0x2ffff,0x30000,0x80001):
                    case(22,order,altitude=altitude,passengers=passengers)
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "carrier", Carrier())
