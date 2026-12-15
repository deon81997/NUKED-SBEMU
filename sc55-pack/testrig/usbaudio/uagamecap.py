#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU
"""uagamecap.py CASE [HC] - USB audio + USB MIDI + USB pad on ONE controller (beta.136): testrig/midi/gamecap.sh's
   script case (miles gssysex mi2 intel: MPUPLAY + the fake Uno, byte-exact by midicap.py) with QEMU's usb-audio on the
   same bus, SBEMU /SC:2 (the AC'97 rig.py has is card 1), a fake pad (--pad), and UATONE's 1 kHz OPL tone sounding the
   whole time MPUPLAY plays. rig.py is run unchanged: its QEMU command line gets the usb-audio device here.
   PASS = midicap PASS (MIDI bytes exact while audio streams) and the WAV a gap-free 1 kHz tone as long as the script.
   env S=/tmp/scr (mkscript.py + MPUPLAY.EXE), SECS (default 75), REPS (script played N times, default 4), MINSECS (tone
   length wanted, default 30)."""
import os, sys, subprocess, runpy
H = os.path.dirname(os.path.abspath(__file__)); MID = os.path.join(H, '..', 'midi')
case, hc = sys.argv[1], (sys.argv[2] if len(sys.argv) > 2 else 'uhci')
S = os.environ.get('S', '/tmp/scr'); secs = os.environ.get('SECS', '75')
wav = '/tmp/ua-gc-%s-%s.wav' % (case, hc); dump = '/tmp/uagc-%s-%s.mem' % (case, hc)
for f in (wav, dump):
    if os.path.exists(f): os.remove(f)
play = 'C:\\T\\MPUPLAY C:\\T\\%s.TXT >> C:\\OUT.TXT' % case.upper()
run = 'SBEMU /VMPU /JOY:1 /MUSB:1 /MIDICAP:1 /SC:2|UATONE|' + '|'.join([play] * int(os.environ.get('REPS', '4'))) + '|UATONE OFF'
P = subprocess.Popen
def popen(args, *a, **k):
    if isinstance(args, list) and args and 'qemu-system' in args[0]:
        args = args + ['-audiodev', 'wav,id=uasnd,path=%s,out.frequency=48000' % wav,
                       '-device', 'usb-audio,audiodev=uasnd,id=ua,bus=u.0']
    return P(args, *a, **k)
subprocess.Popen = popen
os.environ['RIGTAG'] = '-ua' + case
sys.argv = ['rig.py', hc, run, secs, '--dir', S + ':T', '--dump', dump, '--mem', '64', '--pad']
try: runpy.run_path(os.path.join(MID, 'rig.py'), run_name='__main__')
except SystemExit: pass
subprocess.Popen = P
log = os.path.join(MID, 'fakemidi-%s-ua%s.log' % (hc, case))
if not os.path.exists(log): log = os.path.join(MID, 'fakemidi-%s%s.log' % (hc, os.environ['RIGTAG']))
r1 = subprocess.call([sys.executable, os.path.join(MID, 'midicap.py'), dump, log])
r2 = subprocess.call([sys.executable, os.path.join(H, 'uawav.py'), wav, '--min-secs', os.environ.get('MINSECS', '30')])
if os.path.exists(dump): os.remove(dump)
print('uagamecap %s %s: %s' % (case, hc, 'PASS' if r1 == 0 and r2 == 0 else 'FAIL (midicap %d, wav %d)' % (r1, r2)))
sys.exit(0 if r1 == 0 and r2 == 0 else 1)
