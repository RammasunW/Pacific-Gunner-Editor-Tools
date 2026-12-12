from pathlib import Path
from PIL import Image,ImageDraw
from collections import defaultdict,Counter
import json,struct,subprocess,re,math,shutil
r=Path('phsad-model-research'); game=Path('phsad-air-fleet-test/game/Resource');data=game/'data';models=game/'models';textures=game/'textures'; planes=[('a20',4,80),('b17',6,89),('b25',8,92),('b29',10,96),('g4',12,113),('g8',13,115),('ki21',15,124),('ki43',17,127),('ki45',19,130),('ki84',21,133),('p39',23,138),('p47',25,140),('p61',26,142),('tbf',27,144)]
def get(s,kind,name):
 m=re.search(r'struct\s+'+kind+r'\s*=\s*\{\s*string\s+name\s*=\s*"'+re.escape(name)+r'";.*?(?=\nstruct\s+'+kind+r'\s*=|\Z)',s,re.S);assert m,(kind,name);return m.group()
mp=data/'model.dat';sp=data/'shader.dat';ms=mp.read_text(encoding='latin1');ss=sp.read_text(encoding='latin1');opaque=get(ss,'shader','phsad_zero');alpha=get(ss,'shader','plane_prop');report=[]
for name,id,main in planes:
 meta=json.loads((r/f'materials-{id}.json').read_text());lines=(r/f'air-{name}.obj').read_text().splitlines();vt_count=sum(l.startswith('vt ') for l in lines);common=[l for l in lines if not l.startswith('f ')];faces=defaultdict(list);colors={};cur='';steps=[];idx=0;unknown=0;source_uv=[tuple(map(float,l.split()[1:3])) for l in lines if l.startswith('vt ')];extra_uv=[];uvmap={}
 for l in lines:
  if l.startswith('o '):
   cur=l[2:];idx=0;steps=[];refs=meta.get(cur,{})
   if refs:
    geo=next(iter(refs.values()))['geo'];b=Path(f'E:/PHmod/AllData/{id}/{geo}.W2G').read_bytes();o=32
    for i in range(struct.unpack_from('<I',b,28)[0]):
     flag,n,a,c=struct.unpack_from('<4I',b,o+4);steps.extend([refs.get(str(i))]*(c//3));o+=44+n*(32 if flag&256 else 24)+2*(a+c)
  elif l.startswith('f '):
   ref=steps[idx] if idx<len(steps) else None;idx+=1
   if ref is None: key=f'tex{main}';unknown+=1
   else:
    mat=ref['material'];tex=mat.get('tex')
    if tex is None:
     key='solid';col=tuple(max(0,min(255,round(x*255))) if math.isfinite(x) else 128 for x in mat['diffuse'][:3]);colors.setdefault(col,len(colors));token=('solid',col)
     if token not in uvmap:
      extra_uv.append(((colors[col]*32+16)/1024,0.5));uvmap[token]=vt_count+len(extra_uv)
     parts=[]
     for x in l.split()[1:]:
      a=x.split('/');parts.append(a[0]+'/'+str(uvmap[token])+'/'+a[2])
     l='f '+' '.join(parts)
    else:
     key=f'tex{tex}';matrix=mat['uvMatrix'];assert len(matrix)==6 and all(math.isfinite(x) for x in matrix),(name,mat)
     parts=[]
     for x in l.split()[1:]:
      a=x.split('/');old=int(a[1])-1;token=(mat['id'],old)
      if token not in uvmap:
       u,v=source_uv[old];uu=u*matrix[0]+v*matrix[2]+matrix[4];vv=u*matrix[1]+v*matrix[3]+matrix[5];assert math.isfinite(uu) and math.isfinite(vv),(name,mat['id']);extra_uv.append((uu,vv));uvmap[token]=vt_count+len(extra_uv)
      parts.append(a[0]+'/'+str(uvmap[token])+'/'+a[2])
     l='f '+' '.join(parts)
   faces[key].append(l)
 if colors:
  assert len(colors)<=32;im=Image.new('RGB',(1024,16));d=ImageDraw.Draw(im)
  for color,i in colors.items():d.rectangle((i*32,0,i*32+31,15),fill=color)
  im.save(textures/f'air_{name}_solid.bmp')
 for u,v in extra_uv:common.append(f'vt {u} {v}')
 old=models/f'air_{name}.x';shutil.copy2(old,models/f'air_{name}_before_materials.x');components=[]
 for key,flines in faces.items():
  obj=r/f'fixed-{name}-{key}.obj';obj.write_text('\n'.join(common+flines)+'\n');xname=f'air_{name}_{key}.x';subprocess.run(['node',str(r/'to-x.js'),str(obj),str(models/xname)],check=True,stdout=subprocess.DEVNULL)
  shader=f'air_{name}_{key}_shader'
  if key=='solid':template=opaque;texture=f'air_{name}_solid.bmp';oldtex='phsad_84.bmp'
  else:
   tex=int(key[3:]);image=Image.open(f'E:/PHmod/AllData/{tex}.DDS').convert('RGBA');transparent=image.getchannel('A').getextrema()!=(255,255);template=alpha if transparent else opaque;texture=f'air_{name}_{tex}.'+('tga' if transparent else 'bmp');image.save(textures/texture) if transparent else image.convert('RGB').save(textures/texture);oldtex='a_prop.tga' if transparent else 'phsad_84.bmp'
  sh=re.sub(r'(string\s+name\s*=\s*)"[^"]+"',lambda m:m.group(1)+'"'+shader+'"',template,count=1).replace(oldtex,texture);ss+='\n\n'+sh;components.append((key,xname,shader))
 pat=r'struct model\s*=\s*\{\s*string\s+name\s*=\s*"air_'+name+r'_model";.*?(?=\nstruct model\s*=|\Z)';m=re.search(pat,ms,re.S);assert m;chunk=m.group();primary=next((x for x in components if x[0]==f'tex{main}'),components[0]);chunk=re.sub(r'(mesh_lod_(?:high|medium|low)\s*=\s*)"[^"]+"',lambda x:x.group(1)+'"resource\\\\models\\\\'+primary[1]+'"',chunk,count=3);chunk=re.sub(r'(string\s+shader\s*=\s*)"[^"]+"',lambda x:x.group(1)+'"'+primary[2]+'"',chunk,count=1)
 extra=''
 for key,xname,shader in components:
  if key==primary[0]:continue
  extra+=f'\n\tstruct mesh =\n\t{{\n\t\tstring name = "material_{key}";\n\t\tstring mesh_lod_high = "resource\\\\models\\\\{xname}";\n\t\tstring mesh_lod_medium = "resource\\\\models\\\\{xname}";\n\t\tstring mesh_lod_low = "resource\\\\models\\\\{xname}";\n\t\tstring shader = "{shader}";\n\t\tvec3 pos = (0.0, 0.0, 0.0);\n\t\tvec3 ang = (0.0, 0.0, 0.0);\n\t\tint lod = 0;\n\t\tint visible = 1;\n\t}};\n'
 pos=chunk.rfind('};');assert pos>=0;chunk=chunk[:pos]+extra+chunk[pos:];ms=ms[:m.start()]+chunk+ms[m.end():];report.append((name,{k:len(v) for k,v in faces.items()},unknown));print(name,report[-1][1],'unmapped',unknown,flush=True)
Path('phsad-air-fleet-test/material-report.json').write_text(json.dumps(report,indent=2))
