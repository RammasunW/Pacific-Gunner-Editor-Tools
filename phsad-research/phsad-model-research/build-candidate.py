from pathlib import Path
from PIL import Image
import re, subprocess
base=Path('phsad-model-research'); game=base/'game'; models=game/'Resource/models'; tex=game/'Resource/textures'; data=game/'Resource/data'
for i in (84,85,136,137,119,120,176,177): Image.open(f'E:/PHmod/AllData/{i}.DDS').convert('RGB').save(tex/f'phsad_{i}.bmp')
for src,dst,size in [('scene-0-partial.obj','phsad_zero',35),('scene-22-partial.obj','phsad_p38',45),('scene-35-partial.obj','phsad_iowa',800),('scene-36-partial.obj','phsad_yamato',800)]:
 lines=(base/src).read_text().splitlines(); verts=[list(map(float,l.split()[1:4])) for l in lines if l.startswith('v ')]; lo=[min(v[i] for v in verts) for i in range(3)]; hi=[max(v[i] for v in verts) for i in range(3)]; center=[(a+b)/2 for a,b in zip(lo,hi)]; scale=size/max(b-a for a,b in zip(lo,hi)); out=[]
 for line in lines:
  if line.startswith('v '):
   v=list(map(float,line.split()[1:4])); line='v '+' '.join(str((v[i]-center[i])*scale) for i in range(3))
  out.append(line)
 tmp=base/(dst+'.obj');tmp.write_text('\n'.join(out));subprocess.run(['node',str(base/'to-x.js'),str(tmp),str(models/(dst+'.x'))],check=True);print(dst,'bounds',lo,hi,'scale',scale)
p=data/'shader.dat';s=p.read_text(encoding='latin1');wild=s[:s.find('struct shader =',5)]
for name,i in [('phsad_zero',84),('phsad_p38',136),('phsad_iowa',119),('phsad_yamato',176)]:
 t=re.sub(r'name\s*=\s*"wildcat1"',f'name = "{name}"',wild,count=1);t=t.replace('a_wl_v1.bmp',f'phsad_{i}.bmp');s+='\n'+t
p.write_text(s,encoding='latin1')
p=data/'model.dat';s=p.read_text(encoding='latin1')
for name,new in [('wildcat','phsad_p38'),('zero','phsad_zero'),('battleship','phsad_iowa'),('j_cruiser','phsad_yamato')]:
 pat=r'(struct model\s*=\s*\{\s*string\s+name\s*=\s*"'+name+r'";)(.*?)(?=\nstruct model\s*=|\Z)';m=re.search(pat,s,re.S);assert m,name;chunk=m.group(0)
 for key in ('mesh_lod_high','mesh_lod_medium','mesh_lod_low'): chunk=re.sub(r'(string\s+'+key+r'\s*=\s*)"[^"]+"',lambda x:x.group(1)+'"resource\\\\models\\\\'+new+'.x"',chunk,count=1)
 chunk=re.sub(r'(string\s+shader\s*=\s*)"[^"]+"',lambda x:x.group(1)+'"'+new+'"',chunk,count=1);s=s[:m.start()]+chunk+s[m.end():]
p.write_text(s,encoding='latin1')
p=data/'area_leyte_terrain_test.dat';s=p.read_text(encoding='latin1');s=s.replace('event_add_entity: 0.0 enemy j_cruiser ellipse_ship_start','event_add_entity: 0.0 enemy j_cruiser ellipse_ship_start\nevent_add_entity: 0.0 friend a_battleship ellipse_ship_start');p.write_text(s,encoding='latin1')
