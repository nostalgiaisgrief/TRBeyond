"""Extract the owned PC executable's fixed-point visual maths tables."""
from pathlib import Path
import hashlib, struct
from importers.shared.executable import exe_data
root=Path(__file__).resolve().parents[1]
source=root/'data_reference_files/TR3/PC/tomb3.exe'
raw=source.read_bytes()
assert hashlib.sha256(raw).hexdigest()=='9ffe2fada80c0917bb14dc01c6d1624a767da8743107d1f0fcea437258977cbf'
out=['/* Fixed-point tables extracted from the owned TR3 PC executable. */','#ifndef TR3_VISUAL_TABLES_H','#define TR3_VISUAL_TABLES_H']
for name,address,count,fmt,ctype in [('tr3_visual_trig',0x4c8848,8192,'h','int16_t'),('tr3_visual_sine14',0x4d008c,1025,'h','int16_t'),('tr3_visual_atan',0x4cf088,2049,'h','int16_t'),('tr3_visual_octant',0x4cf068,8,'i','int')]:
    values=struct.unpack('<'+str(count)+fmt,exe_data(raw,address,count*struct.calcsize(fmt)))
    out.append(f'static const {ctype} {name}[{count}]={{')
    out.extend(','.join(map(str,values[i:i+24]))+',' for i in range(0,count,24))
    out.append('};')
out.append('#endif')
(root/'src/tr3/render/tr3_visual_tables.h').write_text('\n'.join(out)+'\n')
