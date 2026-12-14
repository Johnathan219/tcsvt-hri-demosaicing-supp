#!/usr/bin/env python3
"""Load one raw Bayer frame into the Genesys-2 DDR3 (DDR-replay bitstream).

Header 47 32 46 02 ("G2F\\x02", LOAD) + width + height, then W*H bytes.
The board stores the bytes in DDR3 and does not run the core or reply;
the JTAG command D (replay_jtag.tcl) then streams the frame into the core
at one byte per cycle. Load speed does not affect the measurement.
"""
import argparse, socket, time
from pathlib import Path

ap = argparse.ArgumentParser()
ap.add_argument("raw", type=Path)
ap.add_argument("--width", type=int, required=True)
ap.add_argument("--height", type=int, required=True)
ap.add_argument("--board-ip", default="192.168.1.102")
ap.add_argument("--host-ip", default="192.168.1.100")
ap.add_argument("--packet", type=int, default=256)  # the board drops 1024-byte payloads
ap.add_argument("--row-delay", type=float, default=0.001)
a = ap.parse_args()
raw = a.raw.read_bytes()
assert len(raw) == a.width * a.height, (len(raw), a.width * a.height)
tx = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
tx.bind((a.host_ip, 1233))
dst = (a.board_ip, 1234)
t0 = time.monotonic()
tx.sendto(b"G2F\x02" + a.width.to_bytes(2, "big") + a.height.to_bytes(2, "big"), dst)
time.sleep(0.05)
for row in range(a.height):
    s = row * a.width
    for off in range(0, a.width, a.packet):
        tx.sendto(raw[s + off:s + min(off + a.packet, a.width)], dst)
    if a.row_delay:
        time.sleep(a.row_delay)
print(f"loaded {a.raw.name} {a.width}x{a.height} into DDR3 in {(time.monotonic()-t0)*1e3:.1f} ms")
