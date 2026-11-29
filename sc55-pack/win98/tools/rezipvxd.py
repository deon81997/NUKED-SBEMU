# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU-MUXED
# rezipvxd.py OLD.zip NEW.zip (repo root): a Win98-VxD-only release (beta.134-w98.1) = OLD with FILES/WIN98/SC55W.VXD,
# HWTEST.TXT and every SOURCE.ZIP member under win98/ that changed in sc55-pack/win98 swapped in. Run with python3 -I.
import zipfile, io, os, sys
old, new = sys.argv[1], sys.argv[2]; W = 'sc55-pack/win98/'
swap = {'NUKEDSB/FILES/WIN98/SC55W.VXD': W + 'vxd/SC55W.VXD', 'NUKEDSB/HWTEST.TXT': 'sc55-pack/pack/HWTEST.TXT'}
def resrc(data):
    zi = zipfile.ZipFile(io.BytesIO(data)); out = io.BytesIO(); n = []
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as zo:
        for i in zi.infolist():
            d = zi.read(i); p = 'sc55-pack/' + i.filename
            if i.filename.startswith('win98/') and os.path.isfile(p) and open(p, 'rb').read() != d:
                d = open(p, 'rb').read(); n.append(i.filename)
            zo.writestr(i, d, compress_type=zipfile.ZIP_DEFLATED)
    print('SOURCE.ZIP:', ' '.join(n)); return out.getvalue()
with zipfile.ZipFile(old) as zi, zipfile.ZipFile(new, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as zo:
    for i in zi.infolist():
        if i.filename in swap: d = open(swap.pop(i.filename), 'rb').read()
        elif i.filename == 'NUKEDSB/FILES/WIN98/SOURCE.ZIP': d = resrc(zi.read(i))
        else: d = zi.read(i)
        zo.writestr(i, d, compress_type=zipfile.ZIP_DEFLATED)
assert not swap, swap
print(new)
