#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU
"""ua.py - USB Audio output tests in QEMU (beta.136): QEMU's usb-audio device (48 kHz, adaptive) writes what it
   plays to a WAV file (-audiodev wav). Boot disk = FreeDOS + JEMMEX + HDPMI32I + output/*.exe (as testrig/midi/rig.py).
   ua.py HC AUTOEXEC_LINES SECONDS [--ac97] [--pad] [--midi] [--unplug T1,T2] [--noaudio] [--tag X]
     HC: uhci ohci ehcicc (EHCI + UHCI companions) xhci
     --ac97: an AC'97 card too (then /SCL lists it first); --pad: fake Xbox 360 pad (testrig/fakepad.py) on the same
     controller; --midi: the fake Uno (testrig/fakemidi.py) on the same controller; --unplug T1,T2: device_del the
     audio device at T1 s, device_add it again at T2 s; --noaudio: no USB audio device at all.
   Out: /tmp/ua-HC[TAG].wav (QEMU's recording), out-HC[TAG].txt (C:\\OUT.TXT), fakemidi-HC[TAG].log; QEMU stderr tail."""
import os, socket, subprocess, sys, time, shutil
HERE = os.path.dirname(os.path.abspath(__file__)); TR = os.path.dirname(HERE); PACK = os.path.dirname(TR)
R = '/home/claude/rel/NUKEDSB/FILES'; FD = os.path.join(TR, 'rufus/res/freedos')
def mon(sock, cmd):
    s = socket.socket(socket.AF_UNIX); s.connect(sock); s.settimeout(1)
    try: s.recv(4096)
    except Exception: pass
    s.sendall((cmd + '\n').encode()); time.sleep(0.5)
    try: r = s.recv(65536)
    except Exception: r = b''
    s.close(); return r
def arg(name, d=None):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else d
def main():
    hc, auto, secs = sys.argv[1], sys.argv[2], float(sys.argv[3])
    tag = arg('--tag', ''); W = '/tmp/uarig-' + hc + tag
    shutil.rmtree(W, ignore_errors=True); os.makedirs(W + '/c/SC55')
    for f in ('KERNEL.SYS', 'COMMAND.COM'): shutil.copy(os.path.join(FD, f), W + '/c/')
    for f in ('JEMM/JEMMEX.EXE', 'HDPMI/HDPMI32I.EXE'): shutil.copy(os.path.join(R, f), W + '/c/SC55/')
    exe = arg('--exe', os.path.join(PACK, 'output'))
    for f in os.listdir(exe):
        if f.endswith('.exe'): shutil.copy(os.path.join(exe, f), W + '/c/SC55/' + f.upper())
    for f in (arg('--files', '').split(',') if arg('--files') else []): shutil.copy(f, W + '/c/' + os.path.basename(f).upper())
    open(W + '/c/CONFIG.SYS', 'w').write('DEVICE=C:\\SC55\\JEMMEX.EXE NOEMS\r\nSHELL=C:\\COMMAND.COM C:\\ /E:1024 /P\r\n')
    open(W + '/c/AUTOEXEC.BAT', 'w').write('@ECHO OFF\r\nC:\\SC55\\HDPMI32I -r\r\nCD \\SC55\r\n' + auto.replace('|', '\r\n') + '\r\nECHO DONE> C:\\DONE.TXT\r\n')
    size = max(64, int(sum(os.path.getsize(os.path.join(d, f)) for d, _, fs in os.walk(W + '/c') for f in fs) / 1e6 * 1.3) + 16)
    subprocess.check_call([sys.executable, os.path.join(TR, 'mkdisk.py'), 'build', W + '/c', W + '/c.img', str(size)], stdout=subprocess.DEVNULL)
    port = 5700 + ['uhci', 'ohci', 'ehcicc', 'xhci'].index(hc) * 4 + int(os.environ.get('RIGPORT', '0'))
    ctl = {'uhci': ['-device', 'piix3-usb-uhci,id=u'], 'ohci': ['-device', 'pci-ohci,id=u'],
           'ehcicc': ['-device', 'ich9-usb-ehci1,id=u', '-device', 'ich9-usb-uhci1,masterbus=u.0,firstport=0',
                      '-device', 'ich9-usb-uhci2,masterbus=u.0,firstport=2', '-device', 'ich9-usb-uhci3,masterbus=u.0,firstport=4'],
           'xhci': ['-device', 'qemu-xhci,id=u']}[hc]
    wav = '/tmp/ua-%s%s.wav' % (hc, tag)
    if os.path.exists(wav): os.remove(wav)
    sock = W + '/mon.sock'
    args = ['qemu-system-i386', '-machine', 'pc', '-cpu', os.environ.get('RIGCPU', 'pentium3'), '-m', '64',
            '-drive', 'file=%s/c.img,format=raw,if=ide' % W, '-display', 'none', '-monitor', 'unix:%s,server,nowait' % sock,
            '-audiodev', 'wav,id=snd,path=%s,out.frequency=%s' % (wav, os.environ.get('UARATE', '48000'))] + ctl
    if '--ac97' in sys.argv: args += ['-audiodev', 'none,id=snd2,timer-period=3300', '-device', 'AC97,audiodev=snd2']
    if '--noaudio' not in sys.argv: args += ['-device', 'usb-audio,audiodev=snd,id=ua,bus=u.0' + os.environ.get('UAOPT', '')]
    if os.environ.get('RIGKVM'): args += ['-accel', 'kvm']
    if os.environ.get('RIGICOUNT'): args += ['-icount', 'shift=' + os.environ['RIGICOUNT']]
    procs = []
    if '--pad' in sys.argv:
        open(W + '/pad.txt', 'w').write('2 buttons=1000 lx=12000\n')
        procs.append(subprocess.Popen([sys.executable, os.path.join(TR, 'fakepad.py'), str(port + 1), W + '/pad.txt'])); time.sleep(0.5)
        args += ['-chardev', 'socket,id=pad,host=127.0.0.1,port=%d' % (port + 1), '-device', 'usb-redir,chardev=pad,id=pad,bus=u.0']
    if '--midi' in sys.argv:
        flog = os.path.join(HERE, 'fakemidi-%s%s.log' % (hc, tag))
        procs.append(subprocess.Popen([sys.executable, os.path.join(TR, 'fakemidi.py'), str(port + 2), flog])); time.sleep(0.5)
        args += ['-chardev', 'socket,id=midi,host=127.0.0.1,port=%d,reconnect=1' % (port + 2), '-device', 'usb-redir,chardev=midi,id=midi,bus=u.0']
    if os.environ.get('RIGCOM1FILE'): args += ['-serial', 'file:' + os.environ['RIGCOM1FILE']]
    args += os.environ.get('RIGQARGS', '').split()
    q = subprocess.Popen(args, stdout=open(W + '/qemu.log', 'w'), stderr=subprocess.STDOUT)
    t0 = time.time()
    unplug = [float(x) for x in arg('--unplug', '').split(',')] if arg('--unplug') else []
    if unplug:
        while time.time() - t0 < unplug[0] and q.poll() is None: time.sleep(0.2)
        mon(sock, 'device_del ua'); print('unplugged at %.1f' % (time.time() - t0))
        if len(unplug) > 1:
            while time.time() - t0 < unplug[1] and q.poll() is None: time.sleep(0.2)
            mon(sock, 'device_add usb-audio,audiodev=snd,id=ua,bus=u.0' + os.environ.get('UAOPT', '')); print('plugged at %.1f' % (time.time() - t0))
    while time.time() - t0 < secs and q.poll() is None: time.sleep(0.5)
    alive = q.poll() is None
    if alive and os.environ.get('UASHOT'): mon(sock, 'screendump ' + os.environ['UASHOT']); time.sleep(1)   # PPM of the screen
    if alive and '--info' in sys.argv: print(mon(sock, 'info usb').decode(errors='replace')[-600:])
    if alive:
        mon(sock, 'quit')                       # QEMU writes the WAV header sizes on a clean quit
        for _ in range(20):
            if q.poll() is not None: break
            time.sleep(0.25)
    q.kill(); q.wait()
    for p in procs: p.kill()
    outn = os.path.join(HERE, 'out-%s%s.txt' % (hc, tag))
    for f, dst in (('OUT.TXT', outn), ('SC55/SBDETAIL.TXT', os.path.join(HERE, 'sbdetail-%s%s.txt' % (hc, tag)))):
        if os.path.exists(dst): os.remove(dst)
        subprocess.call([sys.executable, os.path.join(TR, 'mkdisk.py'), 'get', W + '/c.img', f, dst], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    print('qemu %s, wav %s (%d bytes)' % ('ran to the end' if alive else 'EXITED EARLY', wav, os.path.getsize(wav) if os.path.exists(wav) else -1))
    print(open(W + '/qemu.log').read()[-300:])
main()
