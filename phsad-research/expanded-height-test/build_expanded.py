from pathlib import Path
import struct, math, re, runpy
root=Path(__file__).resolve().parent; game=root/'game'; data=game/'Resource/data'; models=game/'Resource/models'
base=0x400000
source=Path(r'C:\Users\XYZ\Documents\ChatGPT\PHSaD\iwo-port-test\game\PacificGunner-gun-variation.exe')
b=bytearray(source.read_bytes()); u16=lambda o:struct.unpack_from('<H',b,o)[0]; u32=lambda o:struct.unpack_from('<I',b,o)[0]
pe=u32(0x3c); nsec=u16(pe+6); opt=pe+24; sec=opt+u16(pe+20); assert u32(opt+28)==base and u16(opt+70)==0
alignment=u32(opt+32); filealign=u32(opt+36); align=lambda x,a:(x+a-1)//a*a
va=align(u32(opt+56),alignment); raw=align(len(b),filealign); rva_data=va+0x1000; data_va=base+rva_data
section_size=0x1000+400*400*4; raw_size=align(section_size,filealign)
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
 code=b'\x05'+struct.pack('<I',199)+bytes([0x89,0x45,local]);code+=jmp(stub+len(code),address+6)
 b[raw+k*32:raw+k*32+len(code)]=code
# Bounds and row strides for reader and setter.
for addr in (0x4a6dbe,0x4a6dc7,0x4a6def,0x4a6df8,0x4a6eae,0x4a6eb7,0x4a6edf,0x4a6ee8):
 off=addr-base; assert b[off+3:off+7]==struct.pack('<I',199),hex(addr);struct.pack_into('<I',b,off+3,399)
for addr,old,new in [(0x4a6e02,'69 c0 20 03 00 00',bytes.fromhex('69 c0 40 06 00 00')),(0x4a6efa,'69 c9 20 03 00 00',bytes.fromhex('69 c9 40 06 00 00')),(0x4b021c,'69 d2 20 03 00 00',bytes.fromhex('69 d2 40 06 00 00'))]:patch(addr,old,new)
# Replace struct-relative addressing with dedicated 400 x 400 int32 buffer.
patch(0x4a6e0b,'8d 94 01 74 57 00 00',b'\x8d\x90'+struct.pack('<I',data_va)+b'\x90')
patch(0x4a6f03,'8d 8c 0a 74 57 00 00',b'\x8d\x89'+struct.pack('<I',data_va)+b'\x90')
patch(0x4b0222,'8d 84 10 74 57 00 00',b'\x8d\x82'+struct.pack('<I',data_va)+b'\x90')
for addr in (0x4b023b,0x4b0254):
 off=addr-base;assert b[off+3:off+7]==struct.pack('<I',200);struct.pack_into('<I',b,off+3,400)
out=game/'PacificGunner-expanded-height.exe';out.write_bytes(b)
print('Patched executable, buffer VA',hex(data_va),'section size',section_size)
# Put the existing 200x200 island into the center of the enlarged map.
old=[list(map(int,line.split())) for line in (data/'leyte_terrain.map').read_text().splitlines()[:200]]
grid=[[-50]*400 for _ in range(400)]
for r in range(200):
 for c in range(200):grid[r+100][c+100]=old[r][c]
# A 2,000-unit test hill centered well beyond the old +5,000 boundary.
def hill(x,z):return -50+350*max(0,1-math.hypot(x-7000,z)/1000)
def center(i):
 d=i-199
 return 0 if d==0 else 50*d+(25 if d>0 else -25)
for r in range(400):
 z=center(r)
 if abs(z)>1100: continue
 for c in range(400):
  x=center(c)
  if abs(x-7000)<=1100:grid[r][c]=round(hill(x,z))
(data/'expanded_terrain.map').write_text(''.join(' '.join(map(str,r))+'\n' for r in grid)+'end:\n',encoding='ascii')
helper=runpy.run_path(r'C:\Users\XYZ\Documents\ChatGPT\reSunshine\leyte-terrain-test\build_probe.py')
n=21;step=100;verts=[];normals=[];uv=[];faces=[]
for r in range(n):
 z=-1000+r*step
 for c in range(n):
  x=6000+c*step;y=hill(x,z);dx=(hill(x+1,z)-hill(x-1,z))/2;dz=(hill(x,z+1)-hill(x,z-1))/2;l=math.sqrt(dx*dx+1+dz*dz);verts.append((x,y,z));normals.append((-dx/l,1/l,-dz/l));uv.append((x/180,z/180))
  if r<n-1 and c<n-1:
   a=r*n+c; q=a+n; faces.extend(((a,q,q+1),(a,q+1,a+1)))
(models/'expanded_hill.x').write_bytes(helper['binary_mesh'](verts,normals,uv,faces))
for filename,kind in [('model.dat','model'),('friend.dat','friend')]:
 p=data/filename; s=p.read_bytes().decode('latin-1')
 if '"E_extended_hill"' not in s:
  block=helper['clone_block'](s,kind,'E_leyte_island','E_extended_hill')
  if kind=='model':block=block.replace('leyte_bin.x','expanded_hill.x')
  p.write_bytes((s+'\r\n'+block+'\r\n').encode('latin-1'))
for filename in ('area_leyte_terrain_test.dat','area_iwo_no_water.dat'):
 p=data/filename;s=p.read_bytes().decode('latin-1');needle='event_add_entity: 0.0 friend E_iwo_tile_0 origin';s=s.replace(needle,needle+'\r\nevent_add_entity: 0.0 friend E_extended_hill origin') if 'friend E_extended_hill origin' not in s else s;p.write_bytes(s.encode('latin-1'))
# Position seven observers over expanded areas; keep the high observer at center.
p=data/'move.dat'; s=p.read_bytes().decode('latin-1')
positions={
 'east': (7000, 500, 0),
 'ne': (7000, 250, -1400),
 'west': (-7000, 250, 0),
 'north': (0, 250, 7000),
 'south': (0, 250, -7000),
 'nw': (-7000, 250, 7000),
 'se': (7000, 250, -7000),
}
for name,position in positions.items():
 pat=r'(string name = "ellipse_observer_'+name+r'";.*?vec3 pos = )\([^;]+\)'
 s,n=re.subn(pat,lambda m:m.group(1)+'('+', '.join(map(str,position))+')',s,flags=re.S);assert n==1
p.write_bytes(s.encode('latin-1'))
p=data/'map9.dat';s=p.read_bytes().decode('latin-1');
for location in (24,27):
 pat=rf'(\[loc\] {location}\r?\n(?:[^\n]*\n){{3}}height: )[^\r\n]+';s,n=re.subn(pat,lambda m:m.group(1)+r'data\\expanded_terrain.map',s);assert n==1
p.write_bytes(s.encode('latin-1'))
print('Grid: 400 x 400, separate hill at x=7000; original Iwo centered.')

# Scale only gun-position label offsets before the existing centering step.
# Keep the executable's other radar markers and station hook intact.
b=bytearray(out.read_bytes())
for addr,old,const_off in [(0x47bad7,0x6130e8,0x100),(0x47bb13,0x6130d8,0x108)]:
 off=addr-base
 assert b[off:off+2]==b'\xdc\x0d' and struct.unpack_from('<I',b,off+2)[0]==old
 struct.pack_into('<I',b,off+2,base+va+const_off)
for offset,src in [(0x100,0x6130e8),(0x108,0x6130d8)]:
 val=struct.unpack_from('<d',b,src-base)[0]
 struct.pack_into('<d',b,raw+offset,val*0.1)
out.write_bytes(b)
# Expand sky geometry in this test only; preserve normals, UVs and materials.
sky=bytearray((Path(r'C:\Users\XYZ\Documents\ChatGPT\PHSaD\iwo-port-test\game\Resource\models')/'e_sky01.x').read_bytes())
key=b'\x01\x00\x04\x00\x00\x00Mesh'; pos=0; count=0
while (i:=sky.find(key,pos))!=-1:
 p=i+len(key);typ,n=struct.unpack_from('<HI',sky,p)
 if typ==1:p+=6+n
 assert sky[p:p+2]==b'\x0a\x00';p+=2
 typ,n=struct.unpack_from('<HI',sky,p);assert (typ,n)==(6,1)
 nv=struct.unpack_from('<I',sky,p+6)[0];p+=10
 typ,n=struct.unpack_from('<HI',sky,p);assert typ==7 and n==3*nv
 for j in range(n):
  v=struct.unpack_from('<f',sky,p+6+4*j)[0]
  struct.pack_into('<f',sky,p+6+4*j,v*1.5)
 count+=1;pos=p+6+4*n
assert count==1
(models/'e_sky_expanded.x').write_bytes(sky)
p=data/'model.dat';s=p.read_bytes().decode('latin-1')
pattern=r'(struct model =\s*\{\s*string name = "sky_day";.*?mesh_lod_high = ")[^"]+(";)'
s,n=re.subn(pattern,lambda m:m.group(1)+r'resource\\models\\e_sky_expanded.x'+m.group(2),s,count=1,flags=re.S);assert n==1
p.write_bytes(s.encode('latin-1'))
print('Gun-label displacement reduced to 10%; daytime sky mesh enlarged 1.5x.')

# Adapt the stock map references in this test copy. The binary loader still
# expects 400x400 data, so store each stock map in a separate expanded file.
p=data/'map9.dat'; campaign=p.read_bytes().decode('latin-1')
refs=sorted(set(re.findall(r'(?im)^height:\s*data\\\\([^\r\n]+)',campaign)))
adapted=0
for name in refs:
    if name=='expanded_terrain.map' or name.startswith('x2_'): continue
    source_map=data/name
    tokens=source_map.read_text(encoding='ascii').split()
    assert tokens[-1]=='end:' and len(tokens)==40001,(name,len(tokens))
    old=list(map(int,tokens[:-1])); new=[]
    for z in range(400):
        oz=max(0,min(199,z-100))
        new.append(' '.join(str(old[oz*200+max(0,min(199,x-100))]) for x in range(400)))
    target='x2_'+name
    (data/target).write_text('\n'.join(new)+'\nend:\n',encoding='ascii')
    campaign=campaign.replace('height: data\\\\'+name,'height: data\\\\'+target)
    adapted+=1
p.write_bytes(campaign.encode('latin-1'))
print('Adapted',adapted,'stock heightmaps for this test copy.')
