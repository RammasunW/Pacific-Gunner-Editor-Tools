from pathlib import Path
import struct, math, re, runpy
root=Path(__file__).resolve().parent; game=root/'game'; data=game/'Resource/data'; models=game/'Resource/models'
base=0x400000
source=Path(r'C:\Users\XYZ\Documents\ChatGPT\PHSaD\iwo-port-test\game\PacificGunner-gun-variation.exe')
b=bytearray(source.read_bytes()); u16=lambda o:struct.unpack_from('<H',b,o)[0]; u32=lambda o:struct.unpack_from('<I',b,o)[0]
pe=u32(0x3c); nsec=u16(pe+6); opt=pe+24; sec=opt+u16(pe+20); assert u32(opt+28)==base and u16(opt+70)==0
alignment=u32(opt+32); filealign=u32(opt+36); align=lambda x,a:(x+a-1)//a*a
va=align(u32(opt+56),alignment); raw=align(len(b),filealign); rva_data=va+0x1000; data_va=base+rva_data
section_size=0x1000+1200*1200*4; raw_size=align(section_size,filealign)
assert sec+(nsec+1)*40 <= u32(opt+60)
b.extend(bytes(raw-len(b)+raw_size)); sh=sec+nsec*40
struct.pack_into('<8sIIIIIIHHI',b,sh,b'.exthgt\0',section_size,va,raw_size,raw,0,0,0,0,0xE0000060)
struct.pack_into('<H',b,pe+6,nsec+1);struct.pack_into('<I',b,opt+56,align(va+section_size,alignment))
def patch(address,old,new):
 off=address-base;old=bytes.fromhex(old);assert b[off:off+len(old)]==old,(hex(address),b[off:off+len(old)].hex());assert len(old)==len(new);b[off:off+len(old)]=new
def jmp(src,dest):return b'\xe9'+struct.pack('<i',dest-src-5)
# Four six-byte index calculations, moved into a section-local code cave.
for k,(address,local) in enumerate([(0x4a6dab,0xf8),(0x4a6ddc,0xf4),(0x4a6e9b,0xf8),(0x4a6ecc,0xf4)]):
 stub=base+va+k*32
 patch(address,f'83 c0 63 89 45 {local:02x}',jmp(address,stub)+b'\x90')
 code=b'\x05'+struct.pack('<I',599)+bytes([0x89,0x45,local]);code+=jmp(stub+len(code),address+6)
 b[raw+k*32:raw+k*32+len(code)]=code
# Bounds and row strides for reader and setter.
for addr in (0x4a6dbe,0x4a6dc7,0x4a6def,0x4a6df8,0x4a6eae,0x4a6eb7,0x4a6edf,0x4a6ee8):
 off=addr-base; assert b[off+3:off+7]==struct.pack('<I',199),hex(addr);struct.pack_into('<I',b,off+3,1199)
for addr,old,new in [(0x4a6e02,'69 c0 20 03 00 00',bytes.fromhex('69 c0 c0 12 00 00')),(0x4a6efa,'69 c9 20 03 00 00',bytes.fromhex('69 c9 c0 12 00 00')),(0x4b021c,'69 d2 20 03 00 00',bytes.fromhex('69 d2 c0 12 00 00'))]:patch(addr,old,new)
# Replace struct-relative addressing with dedicated 1200 x 1200 int32 buffer.
patch(0x4a6e0b,'8d 94 01 74 57 00 00',b'\x8d\x90'+struct.pack('<I',data_va)+b'\x90')
patch(0x4a6f03,'8d 8c 0a 74 57 00 00',b'\x8d\x89'+struct.pack('<I',data_va)+b'\x90')
patch(0x4b0222,'8d 84 10 74 57 00 00',b'\x8d\x82'+struct.pack('<I',data_va)+b'\x90')
for addr in (0x4b023b,0x4b0254):
 off=addr-base;assert b[off+3:off+7]==struct.pack('<I',200);struct.pack_into('<I',b,off+3,1200)
out=game/'PacificGunner-philippines-selection.exe';out.write_bytes(b)
print('Patched executable, buffer VA',hex(data_va),'section size',section_size)
raw_offset = raw
# PHSaD Mariana heightmap: Guam is the southern landmass (x 14..53, y 881..930).
raw=struct.unpack('>712800h',Path(r'E:\PHmod\Terra\philipp.raw').read_bytes())
def sample(x,z):
    sx=274.5+x/1000; sy=755.5-z/1000
    ix,iy=math.floor(sx),math.floor(sy);fx=sx-ix;fy=sy-iy
    def v(a,b):
        a=max(245,min(304,a));b=max(726,min(785,b))
        q=raw[b*660+a]
        return -50 if q==-9999 else max(25,q*374/346)
    return ((1-fx)*(1-fy)*v(ix,iy)+fx*(1-fy)*v(ix+1,iy)+(1-fx)*fy*v(ix,iy+1)+fx*fy*v(ix+1,iy+1))
def center(i):
    d=i-599
    return 0 if d==0 else 50*d+(25 if d>0 else -25)
# Stream rows to avoid holding the large text file in memory.
with (data/'philippines_selection_1200.map').open('w',encoding='ascii',newline='\n') as f:
    for r in range(1200):
        z=center(r)
        f.write(' '.join(str(round(sample(center(c),z))) for c in range(1200))+'\n')
    f.write('end:\n')
helper=runpy.run_path(r'C:\Users\XYZ\Documents\ChatGPT\reSunshine\leyte-terrain-test\build_probe.py')
def tile(tx,tz):
    n=31; verts=[];norms=[];uv=[];faces=[]
    for r in range(n):
        z=-30000+tz*30000+r*1000
        for c in range(n):
            x=-30000+tx*30000+c*1000;y=sample(x,z)
            dx=(sample(x+1,z)-sample(x-1,z))/2;dz=(sample(x,z+1)-sample(x,z-1))/2;l=math.sqrt(dx*dx+1+dz*dz)
            verts.append((x,y,z));norms.append((-dx/l,1/l,-dz/l));uv.append((x/180,z/180))
            if r<n-1 and c<n-1:
                a=r*n+c;b=a+n;faces.extend(((a,b,b+1),(a,b+1,a+1)))
    return verts,norms,uv,faces
for z in range(2):
 for x in range(2):
    i=z*2+x;(models/f'philipp_tile_{i}.x').write_bytes(helper['binary_mesh'](*tile(x,z)))
for filename,kind in [('model.dat','model'),('friend.dat','friend')]:
 p=data/filename;s=p.read_bytes().decode('latin-1')
 for i in range(4):
    name=f'E_philipp_tile_{i}'
    if not re.search(r'\bname\s*=\s*"'+name+r'";',s,re.I):
        block=helper['clone_block'](s,kind,'E_leyte_island',name)
        if kind=='model':block=block.replace('leyte_bin.x',f'philipp_tile_{i}.x')
        s+='\r\n'+block+'\r\n'
 p.write_bytes(s.encode('latin-1'))
# Start from the existing stationary observer test, with no sky and no Iwo tiles.
p=data/'area_leyte_terrain_test.dat';s=p.read_bytes().decode('latin-1')
s=re.sub(r'^;?event_add_entity: 0\.0 friend (?:sky_day|E_iwo_tile_[0-3]|E_extended_hill) origin\r?\n','',s,flags=re.M)
needle='event_add_entity: 0.0 friend water origin'
assert needle in s
s=s.replace(needle,needle+'\r\n'+'\r\n'.join(f'event_add_entity: 0.0 friend E_philipp_tile_{i} origin' for i in range(4)))
s=s.replace('IWO TILES: WATER ON','PHILIPPINES: WATER ON')
(data/'area_philippines_selection.dat').write_bytes(s.encode('latin-1'))
without=s.replace('event_add_entity: 0.0 friend water origin\r\n','').replace('PHILIPPINES: WATER ON','PHILIPPINES: WATER OFF')
assert 'friend water origin' not in without
(data/'area_philippines_selection_dry.dat').write_bytes(without.encode('latin-1'))
p=data/'map9.dat';s=p.read_bytes().decode('latin-1')
for loc,title,config in [(24,'Philippines - Water Off','area_philippines_selection_dry.dat'),(27,'Philippines - Water On','area_philippines_selection.dat')]:
 pat=rf'(\[loc\] {loc}\r?\n)(?:[^\n]*\n){{4}}'
 fields='\r\n'.join((f'name: {title}',r'config: data\\'+config,r'path: data\\pth_area_leytegulf.dat',r'height: data\\philippines_selection_1200.map',''))
 s,n=re.subn(pat,lambda m:m.group(1)+fields,s);assert n==1
p.write_bytes(s.encode('latin-1'))
p=data/'move.dat';s=p.read_bytes().decode('latin-1')
positions={'south':(0,600,-26000),'north':(0,600,26000),'west':(-17500,500,-13000),'east':(23000,600,0),'ne':(18000,600,18000),'nw':(-18000,600,18000),'se':(18000,600,-18000),'high':(0,1000,0)}
for name,xyz in positions.items():
 xyz=(xyz[0],round(max(0,sample(xyz[0],xyz[2])))+400,xyz[2])
 pat=r'(string name = "ellipse_observer_'+name+r'";.*?vec3 pos = )\([^;]+\)'
 s,n=re.subn(pat,lambda m:m.group(1)+'('+', '.join(map(str,xyz))+')',s,flags=re.S);assert n==1
s,n=re.subn(r'(string name = "leyte_probe_ship";.*?vec3 pos = )\([^;]+\)',lambda m:m.group(1)+'(25000, 24, 15000)',s,flags=re.S);assert n==1
p.write_bytes(s.encode('latin-1'))
# Scale gun-label displacement for up to 60,000 units of separation.
b=bytearray(out.read_bytes())
for addr,old,ofs in [(0x47bad7,0x6130e8,0x100),(0x47bb13,0x6130d8,0x108)]:
 off=addr-base;assert b[off:off+2]==b'\xdc\x0d' and struct.unpack_from('<I',b,off+2)[0]==old
 struct.pack_into('<I',b,off+2,base+va+ofs);v=struct.unpack_from('<d',b,old-base)[0];struct.pack_into('<d',b,raw_offset+ofs,v*.03)
out.write_bytes(b)
print('Philippines selection created: 1200x1200; four mesh tiles; sky omitted.')
# Generate compatible-size copies for stock levels, preserving legacy edge clamping.
p=data/'map9.dat';s=p.read_bytes().decode('latin-1');refs=sorted(set(re.findall(r'(?im)^height:\s*data\\\\(x2_[^\r\n]+)',s)))
for name in refs:
    original=name[3:]; toks=(data/original).read_text(encoding='ascii').split();assert len(toks)==40001 and toks[-1]=='end:'
    old=[list(map(int,toks[r*200:(r+1)*200])) for r in range(200)]
    rows=[' '.join(map(str,[row[0]]*500+row+[row[-1]]*500))+'\n' for row in old]
    target='x6_'+original
    with (data/target).open('w',encoding='ascii',newline='\n') as f:
        for z in range(1200):f.write(rows[max(0,min(199,z-500))])
        f.write('end:\n')
    s=s.replace('height: data\\\\'+name,'height: data\\\\'+target)
p.write_bytes(s.encode('latin-1'))
print('Generated',len(refs),'compatible-size stock maps; originals retained.')
