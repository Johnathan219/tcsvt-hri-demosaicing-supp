#!/usr/bin/env python3
"""DDR3-only Genesys-2 bitstream: demosaic raw frames, return RGB + on-chip record.

Per image: RUN header (47 32 46 03, w, h) + W*H Bayer bytes -> the board stores
the frame in DDR3, replays it into the core at one byte per 150-MHz clock,
writes RGB and a 32-byte perf record to DDR3, then sends
  ceil16(ceil(3WH/32) + 1) * 32 bytes:  RGB888 [0, 3WH), record word at 32*NRGB.
--replays N then sends REPLAY (47 32 46 05) N times; each must give the same
RGB and cycle count. Records are appended as JSON lines to --log.

jobs file: one "raw_path width height out_rgb" per line.
"""
import argparse, json, socket, sys, time
from pathlib import Path

MAG = b"G2F"


def rec_fields(word):
    v = int.from_bytes(word, "little")
    f = lambda lo, n: (v >> lo) & ((1 << n) - 1)
    return dict(core_hz=f(0, 32), sig=f"{f(32, 32):08x}", outpix=f(64, 32),
                starve=f(96, 32), cycles=f(128, 32), h=f(160, 16), w=f(176, 16),
                tag=chr(f(192, 8)), magic=f"{f(200, 16):04x}", seq=f(216, 8),
                ovf=f(248, 1))


def drain(rx):
    rx.settimeout(0.01)
    try:
        while True:
            rx.recvfrom(4096)
    except socket.timeout:
        pass


def receive(rx, nbytes, timeout):
    buf = bytearray()
    rx.settimeout(0.05)
    t_end = time.monotonic() + timeout
    while len(buf) < nbytes and time.monotonic() < t_end:
        try:
            p, _ = rx.recvfrom(4096)
            buf += p
        except socket.timeout:
            pass
    return bytes(buf)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("jobs", type=Path)
    ap.add_argument("--board-ip", default="192.168.1.102")
    ap.add_argument("--host-ip", default="192.168.1.100")
    ap.add_argument("--packet", type=int, default=256)   # board RX FIFO: <= 256 B payloads
    ap.add_argument("--row-delay", type=float, default=0.001)
    ap.add_argument("--gap", type=int, default=8192, help="readback idle cycles per 512 B")
    ap.add_argument("--replays", type=int, default=0)
    ap.add_argument("--timeout", type=float, default=20.0)
    ap.add_argument("--log", type=Path, required=True)
    a = ap.parse_args()

    rx = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    rx.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 32 * 1024 * 1024)
    rx.bind((a.host_ip, 1235))
    tx = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    tx.bind((a.host_ip, 1233))
    dst = (a.board_ip, 1234)
    tx.sendto(MAG + b"\x04" + b"\x00\x00" + a.gap.to_bytes(2, "big"), dst)
    time.sleep(0.01)

    nfail = 0
    with a.log.open("a") as log:
        for line in a.jobs.read_text().split("\n"):
            if not line.strip():
                continue
            raw_path, w, h, out = line.split()
            w, h = int(w), int(h)
            raw = Path(raw_path).read_bytes()
            assert len(raw) == w * h, (raw_path, len(raw), w * h)
            nb = 3 * w * h
            nrgb = (nb + 31) // 32
            ntot = ((nrgb + 1 + 15) // 16) * 16 * 32
            results = []
            for k in range(1 + a.replays):
                drain(rx)
                t0 = time.monotonic()
                if k == 0:
                    tx.sendto(MAG + b"\x03" + w.to_bytes(2, "big") + h.to_bytes(2, "big"), dst)
                    time.sleep(0.02)
                    for row in range(h):
                        s = row * w
                        for off in range(0, w, a.packet):
                            tx.sendto(raw[s + off:s + min(off + a.packet, w)], dst)
                        if a.row_delay:
                            time.sleep(a.row_delay)
                else:
                    tx.sendto(MAG + b"\x05" + b"\x00" * 4, dst)
                data = receive(rx, ntot, a.timeout)
                dt = time.monotonic() - t0
                if len(data) != ntot:
                    print(f"FAIL {Path(out).stem} run{k}: received {len(data)} of {ntot} bytes", flush=True)
                    results.append(None)
                    break
                r = rec_fields(data[32 * nrgb:32 * nrgb + 32])
                r.update(image=Path(out).stem, run=k, host_s=round(dt, 3),
                         rgb_same=(k == 0 or data[:nb] == results[0][1]))
                ok = (r["tag"] == "D" and r["magic"] == "a55a" and r["w"] == w and r["h"] == h
                      and r["outpix"] == w * h and r["starve"] == 0 and r["ovf"] == 0 and r["rgb_same"])
                r["ok"] = ok
                log.write(json.dumps(r) + "\n"); log.flush()
                print(f"{r['image']} run{k}: cycles={r['cycles']} starve={r['starve']} sig={r['sig']} "
                      f"ovf={r['ovf']} same={r['rgb_same']} {'OK' if ok else 'BAD'} ({dt:.2f} s)", flush=True)
                results.append((r, data[:nb]))
                if k == 0:
                    Path(out).parent.mkdir(parents=True, exist_ok=True)
                    Path(out).write_bytes(data[:nb])
            if any(x is None or not x[0]["ok"] for x in results):
                nfail += 1
    print(f"DONE fails={nfail}")
    sys.exit(1 if nfail else 0)


if __name__ == "__main__":
    main()
