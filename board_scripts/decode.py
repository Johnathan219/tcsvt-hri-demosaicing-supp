#!/usr/bin/env python3
# decode REC / TIMEOUT lines from replay_jtag.tcl or read_rec_jtag.tcl
import sys, re
for line in sys.stdin:
    m = re.match(r"(REC|TIMEOUT) (\S+) (\S+) ([0-9a-f]{58})", line.strip()) or \
        re.match(r"(REC)() ()([0-9a-f]{58})", line.strip())
    if not m: continue
    v = int(m.group(4), 16); f = lambda hi, lo: (v >> lo) & ((1 << (hi-lo+1)) - 1)
    tag = chr(f(199,192)); w, h = f(191,176), f(175,160)
    cyc, st, op, sig, hz = f(159,128), f(127,96), f(95,64), f(63,32), f(31,0)
    if tag == "Q":
        fl = sig >> 16
        names = ["calib","st2","st1","st0","ui_primed","ld_tog","ld_done_tog","fill_tog",
                 "c_busy","rp_primed","credit","wf_valid","pk_wv","app_rdy","wdf_rdy","sz_have"]
        flags = " ".join(f"{n}={(fl >> (15-i)) & 1}" for i, n in enumerate(names))
        rs = (fl >> 12) & 7
        print(f"Q seq={f(223,216)} rp={w}x{h} wr_words={cyc>>8:,} ld_bytes={st>>8:,} ld_hdrs={st&255} "
              f"rd_ret={op>>8:,} nwords={sig&0xffff:,} state={rs} | {flags}")
        continue
    px = max(w*h, 1); hz = hz or 1; cyc = cyc or 1
    print(f"{m.group(1)} cmd={m.group(2)} seq={f(223,216)} tag={tag} {w}x{h} cycles={cyc:,} "
          f"starve={st:,} outpix={op:,} sig={sig:08x} core={hz/1e6:.3f}MHz | "
          f"{cyc/px:.4f} cyc/px, {cyc/hz*1e3:.3f} ms, {px*hz/cyc/1e6:.2f} MPix/s")
