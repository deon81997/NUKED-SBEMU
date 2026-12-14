#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU
"""uawav.py WAV [--expect L,R,B] [--min-secs S] - checks QEMU's usb-audio recording (testrig/usbaudio/ua.py):
   finds the tone segments (5 ms windows, RMS above -40 dBFS on a channel), their pitch (FFT peak, Hz) and level
   (dBFS RMS) per channel, and the gaps INSIDE a segment (a 5 ms window more than 20 dB under the segment's level).
   Last line: PASS (every tone segment >= min-secs, pitch 1000 Hz +-0.5 %, no gap) or FAIL with the reason.
   --expect L,R,B: the segments in order should be left only, right only, both (SBDIAG TONE)."""
import sys, wave, numpy as np
def main():
    raw = open(sys.argv[1], 'rb').read()     # read by hand: a QEMU killed before its quit leaves the sizes at 0
    fmt = raw.find(b'fmt '); dat = raw.find(b'data')
    ch = int.from_bytes(raw[fmt + 10:fmt + 12], 'little'); rate = int.from_bytes(raw[fmt + 12:fmt + 16], 'little')
    body = raw[dat + 8:]; body = body[:len(body) // (2 * ch) * 2 * ch]
    a = np.frombuffer(body, dtype=np.int16).astype(np.float64).reshape(-1, ch) / 32768.0
    minsecs = float(sys.argv[sys.argv.index('--min-secs') + 1]) if '--min-secs' in sys.argv else 2.0
    expect = sys.argv[sys.argv.index('--expect') + 1].split(',') if '--expect' in sys.argv else None
    win = rate // 200; nw = len(a) // win
    rms = np.sqrt((a[:nw * win].reshape(nw, win, ch) ** 2).mean(axis=1) + 1e-20)
    db = 20 * np.log10(rms)
    on = (db > -40).any(axis=1)
    segs = []; i = 0
    while i < nw:
        if on[i]:
            j = i
            while j < nw and (on[j] or (j + 1 < nw and on[j + 1]) or (j + 2 < nw and on[j + 2])): j += 1   # 10 ms holes stay inside
            segs.append((i, j)); i = j
        else: i += 1
    print('%s: %d Hz, %d ch, %.1f s, %d segment(s)' % (sys.argv[1], rate, ch, len(a) / rate, len(segs)))
    bad = []; good = []
    for k, (s, e) in enumerate(segs):
        secs = (e - s) * win / rate
        x = a[s * win:e * win]
        lv = [20 * np.log10(np.sqrt((x[:, c] ** 2).mean()) + 1e-20) for c in range(ch)]
        side = 'B' if min(lv) > -40 else ('L' if lv[0] > lv[1] else 'R')
        c = 0 if side != 'R' else 1
        seg = x[int(0.1 * rate):max(int(0.1 * rate) + 1, len(x) - int(0.1 * rate)), c]
        if len(seg) > rate // 10:
            sp = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))); f = np.fft.rfftfreq(len(seg), 1.0 / rate)
            pk = int(np.argmax(sp[1:])) + 1
            if 1 < pk < len(sp) - 1:   # parabolic interpolation
                y0, y1, y2 = np.log(sp[pk - 1] + 1e-30), np.log(sp[pk] + 1e-30), np.log(sp[pk + 1] + 1e-30)
                d = 0.5 * (y0 - y2) / (y0 - 2 * y1 + y2); hz = (pk + d) * rate / len(seg)
            else: hz = f[pk]
        else: hz = 0
        ref = db[s + 4:e - 4, c] if e - s > 10 else db[s:e, c]
        med = np.median(ref) if len(ref) else -99
        gaps = np.where(ref < med - 20)[0]
        gtxt = ''
        if len(gaps):
            gtxt = ', GAPS %d windows, first at %.3f s' % (len(gaps), (s + 4 + gaps[0]) * win / rate)
        print('  %d: %.3f-%.3f s (%.2f s) %s  %.2f Hz  level L %.1f R %.1f dBFS%s' % (k, s * win / rate, e * win / rate, secs, side, hz, lv[0], lv[1] if ch > 1 else -99, gtxt))
        if secs >= minsecs:
            good.append(side)
            if abs(hz - 1000) > 5: bad.append('segment %d pitch %.1f Hz' % (k, hz))
            if len(gaps): bad.append('segment %d has gaps' % k)
    if expect and good[:len(expect)] != expect: bad.append('segments %s, expected %s' % (','.join(good), ','.join(expect)))
    if not good: bad.append('no tone segment of %.1f s or more' % minsecs)
    print('FAIL: ' + '; '.join(bad) if bad else 'PASS')
    sys.exit(1 if bad else 0)
main()
