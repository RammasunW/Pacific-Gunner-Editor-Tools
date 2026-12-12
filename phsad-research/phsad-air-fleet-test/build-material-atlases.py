from pathlib import Path
from PIL import Image
import re,json,math,subprocess,shutil
r=Path('phsad-model-research');game=Path('phsad-air-fleet-test/game/Resource');models=game/'models';texdir=game/'textures';data=game/'data';report=json.loads(Path('phsad-air-fleet-test/material-report.json').read_text());mp=data/'model.dat';sp=data/'shader.dat';ms=Path('phsad-air-fleet-test/model-before-materials.dat').read_text(encoding='latin1');ss=Path('phsad-air-fleet-test/shader-before-materials.dat').read_text(encoding='latin1');m=re.search(r'struct shader\s*=\s*\{\s*string\s+name\s*=\s*"plane_prop";.*?(?=\nstruct shader\s*=|\Z)',ss,re.S);assert m;template=m.group()
for name,groups,unknown in report:
 assert len(groups)<=4,(name,groups);atlas=Image.new('RGBA',(2048,1024),(0,0,0,0));slots={};
 for i,key in enumerate(groups):
  prefix=f'air_{name}_solid.bmp' if key=='solid' else None
  if prefix:src=texdir/prefix
  else:
   tid=key[3:];matches=list(texdir.glob(f'air_{name}_{tid}.*'));assert len(matches)==1,(name,key,matches);src=matches[0]
  im=Image.open(src).convert('RGBA');assert im.width<=1024 and im.height<=512,(name,key,im.size);x=(i%2)*1024;y=(i//2)*512;atlas.paste(im,(x,y));slots[key]=(x,y,im.width,im.height)
 atlas.save(texdir/f'air_{name}_atlas.tga')
 orig=(r/f'air-{name}.obj').read_text().splitlines();common=[l for l in orig if l.startswith('v ') or l.startswith('vn ')];uvout=[];faces=[];wrapped=0
 for key in groups:
  uvs=[];fl=[]
  for line in (r/f'fixed-{name}-{key}.obj').read_text().splitlines():
   if line.startswith('vt '):uvs.append(tuple(map(float,line.split()[1:3])))
   elif line.startswith('f '):fl.append(line)
  cache={};x,y,w,h=slots[key]
  for line in fl:
   parts=[]
   for v in line.split()[1:]:
    a=v.split('/');idx=int(a[1])-1 if a[1] else None
    if idx not in cache:
     u,vv=uvs[idx] if idx is not None else (0.0,0.0)
     if not (0<=u<=1 and 0<=vv<=1):wrapped+=1;u=u-math.floor(u) if u<0 or u>1 else u;vv=vv-math.floor(vv) if vv<0 or vv>1 else vv
     uvout.append(((x+.5+u*(w-1))/2048,(y+.5+vv*(h-1))/1024));cache[idx]=len(uvout)
    parts.append(a[0]+'/'+str(cache[idx])+'/'+a[2])
   faces.append('f '+' '.join(parts))
 obj=r/f'atlas-{name}.obj';obj.write_text('\n'.join(common+[f'vt {u} {v}' for u,v in uvout]+faces)+'\n');subprocess.run(['node',str(r/'to-x.js'),str(obj),str(models/f'air_{name}_atlas.x')],check=True,stdout=subprocess.DEVNULL)
 sh=re.sub(r'(string\s+name\s*=\s*)"[^"]+"',lambda m:m.group(1)+'"air_'+name+'_atlas_shader"',template,count=1).replace('a_prop.tga',f'air_{name}_atlas.tga');ss+='\n\n'+sh
 pat=r'struct model\s*=\s*\{\s*string\s+name\s*=\s*"air_'+name+r'_model";.*?(?=\nstruct model\s*=|\Z)';m=re.search(pat,ms,re.S);assert m;chunk=m.group();chunk=re.sub(r'(mesh_lod_(?:high|medium|low)\s*=\s*)"[^"]+"',lambda m:m.group(1)+'"resource\\\\models\\\\air_'+name+'_atlas.x"',chunk,count=3);chunk=re.sub(r'(string\s+shader\s*=\s*)"[^"]+"',lambda m:m.group(1)+'"air_'+name+'_atlas_shader"',chunk,count=1);ms=ms[:m.start()]+chunk+ms[m.end():];print(name,'faces',len(faces),'uv outside 0-1',wrapped,flush=True)
mp.write_text(ms,encoding='latin1');sp.write_text(ss.rstrip()+'\n',encoding='latin1')
