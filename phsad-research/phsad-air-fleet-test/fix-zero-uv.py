from pathlib import Path
from PIL import Image
import json,math,struct,shutil
root=Path('phsad-model-research');game=Path('phsad-air-fleet-test/game/Resource');models=game/'models';textures=game/'textures';reports=json.loads(Path('phsad-air-fleet-test/material-report-zero.json').read_text());bad=json.loads(Path('phsad-air-fleet-test/rigging-triangles.json').read_text());backup=Path('phsad-air-fleet-test/models-before-uv-and-rigging');backup.mkdir(exist_ok=True)
def blend(a,b,t):return [a[i]+(b[i]-a[i])*t for i in range(len(a))]
def clip(poly,k,bound,keep_above):
 out=[]
 for i,e in enumerate(poly):
  s=poly[i-1];inside=lambda p: p[6+k]>=bound-1e-9 if keep_above else p[6+k]<=bound+1e-9
  si,ei=inside(s),inside(e)
  if si!=ei:
   denom=e[6+k]-s[6+k]
   if abs(denom)>1e-15:out.append(blend(s,e,(bound-s[6+k])/denom))
  if ei:out.append(e)
 return out
def binary_mesh(v,n,uv,faces):
 def name(s):s=s.encode();return struct.pack('<HI',1,len(s))+s
 def ints(a):return struct.pack('<HI',6,len(a))+struct.pack('<%dI'%len(a),*a)
 def flt(rows): vals=[x for row in rows for x in row];return struct.pack('<HI',7,len(vals))+struct.pack('<%df'%len(vals),*vals)
 op=struct.pack('<H',10);cl=struct.pack('<H',11);ind=ints([len(faces)]+[x for a in faces for x in (3,*a)])
 return b'xof 0303bin 0032'+name('Mesh')+name('Aircraft')+op+ints([len(v)])+flt(v)+ind+name('MeshNormals')+op+ints([len(n)])+flt(n)+ind+cl+name('MeshTextureCoords')+op+ints([len(uv)])+flt(uv)+cl+cl
for name,groups,_ in reports:
 coords=[];norm=[];uvout=[];faces=[];removed=0;split=0;wire_set={tuple(x) for x in bad.get(name,[])}
 def addtri(tri,slot,tile):
  x,y,w,h=slot;start=len(coords)
  for z in tri:
   coords.append(tuple(z[:3]));norm.append(tuple(z[3:6]));u,v=z[6]-tile[0],z[7]-tile[1];uvout.append(((x+.5+u*(w-1))/2048,(y+.5+v*(h-1))/1024))
  faces.append((start,start+1,start+2))
 for no,key in enumerate(groups):
  file=root/f'fixed-{name}-{key}.obj';vs=[];ns=[];uvs=[];fl=[]
  for l in file.read_text().splitlines():
   if l.startswith('v '):vs.append(tuple(map(float,l.split()[1:4])))
   elif l.startswith('vn '):ns.append(tuple(map(float,l.split()[1:4])))
   elif l.startswith('vt '):uvs.append(tuple(map(float,l.split()[1:3])))
   elif l.startswith('f '):fl.append([q.split('/') for q in l.split()[1:]])
  if key=='solid':p=textures/f'air_{name}_solid.bmp'
  else:
   matches=list(textures.glob(f'air_{name}_{key[3:]}.*'));assert len(matches)==1,(name,key);p=matches[0]
  im=Image.open(p);slot=((no%2)*1024,(no//2)*512,im.width,im.height)
  for f in fl:
   vi=tuple(int(q[0])-1 for q in f);xyz=[vs[i] for i in vi];u=[uvs[int(q[1])-1] if q[1] else (0.,0.) for q in f];normal=[ns[int(q[2])-1] for q in f]
   if any(not all(math.isfinite(v) for v in n) for n in normal):
    a=[xyz[1][i]-xyz[0][i] for i in range(3)];b=[xyz[2][i]-xyz[0][i] for i in range(3)];nn=[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];length=math.sqrt(sum(x*x for x in nn));normal=[tuple(x/length for x in nn) if length>1e-9 else (0.,1.,0.)]*3
   tri=[list(xyz[i])+list(normal[i])+list(u[i]) for i in range(3)]
   if vi in wire_set:
    removed+=1
    pairs=[(0,1),(1,2),(2,0)];pairs.sort(key=lambda ij:sum((xyz[ij[0]][k]-xyz[ij[1]][k])**2 for k in range(3)),reverse=True)
    for ia,ib in pairs[:2]:
     a=tri[ia][:];b=tri[ib][:];axis=1 if name=='p61' else 0;aa=a[:];bb=b[:];a[axis]-=.08;aa[axis]+=.08;b[axis]-=.08;bb[axis]+=.08
     for piece in ([a,aa,b],[b,aa,bb],[b,aa,a],[bb,aa,b]):addtri(piece,slot,(0,0))
    continue
   min_u=math.floor(min(z[6] for z in tri));max_u=math.ceil(max(z[6] for z in tri))-1;min_v=math.floor(min(z[7] for z in tri));max_v=math.ceil(max(z[7] for z in tri))-1;max_u=max(min_u,max_u);max_v=max(min_v,max_v)
   assert max_u-min_u<8 and max_v-min_v<8,(name,key,u)
   pieces=0
   for tu in range(min_u,max_u+1):
    for tv in range(min_v,max_v+1):
     poly=tri
     for axis,bound,above in [(0,tu,True),(0,tu+1,False),(1,tv,True),(1,tv+1,False)]:poly=clip(poly,axis,bound,above) if poly else []
     if len(poly)>=3:
      for j in range(1,len(poly)-1):addtri([poly[0],poly[j],poly[j+1]],slot,(tu,tv));pieces+=1
   if pieces>1:split+=1
 assert len(coords)<65536,(name,len(coords));assert removed==len(wire_set),(name,removed,len(wire_set));dest=models/f'air_{name}_atlas.x';saved=backup/dest.name
 if not saved.exists():shutil.copy2(dest,saved)
 dest.write_bytes(binary_mesh(coords,norm,uvout,faces));print(name,'faces',len(faces),'split',split,'rigging',removed,'binary bytes',dest.stat().st_size,flush=True)
