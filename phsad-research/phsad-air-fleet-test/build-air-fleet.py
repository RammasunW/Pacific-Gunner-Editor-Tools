from pathlib import Path
from PIL import Image
import re,subprocess,math,json
root=Path('phsad-model-research');game=Path('phsad-air-fleet-test/game/Resource');data=game/'data';models=game/'models';textures=game/'textures'; props=json.loads(Path('phsad-air-fleet-test/prop-positions.json').read_text())
planes=[('a20',4,80,'friend','bomber',60),('a6',0,84,'enemy','fighter',35),('b17',6,89,'friend','bomber',100),('b25',8,92,'friend','bomber',70),('b29',10,96,'friend','bomber',125),('g4',12,113,'enemy','bomber',75),('g8',13,115,'enemy','bomber',100),('ki21',15,124,'enemy','bomber',70),('ki43',17,127,'enemy','fighter',35),('ki45',19,130,'enemy','fighter',50),('ki84',21,133,'enemy','fighter',35),('p38',22,136,'friend','fighter',45),('p39',23,138,'friend','fighter',35),('p47',25,140,'friend','fighter',40),('p61',26,142,'friend','fighter',60),('tbf',27,144,'friend','torpedo',55)]
def extract(s,kind,name):
 m=re.search(r'(?:^|\n)struct\s+'+kind+r'\s*=\s*\{\s*string\s+name\s*=\s*"'+re.escape(name)+r'";.*?(?=\nstruct\s+'+kind+r'\s*=|\Z)',s,re.S)
 if not m:raise ValueError((kind,name))
 return m.group().strip()
def replacefield(s,k,v):
 s,n=re.subn(r'(string\s+'+k+r'\s*=\s*)"[^"]+"',lambda m:m.group(1)+'"'+v+'"',s,count=1);assert n;return s
files={n:(data/f'{n}.dat').read_text(encoding='latin1') for n in ['model','enemy','shader','weapon','ammo']}
for t in ['bomb','air_torpedo']:
 for kind in ['ammo','weapon']:
  source=extract(files[kind],kind,'enemy_'+t);c=replacefield(source,'name','phsad_friend_'+t).replace('ENT_TYPE_ENEMY_'+kind.upper(),'ENT_TYPE_FRIEND_'+kind.upper());
  if kind=='weapon':c=replacefield(c,'ammo','phsad_friend_'+t)
  files[kind]+='\n\n'+c
base_shader=extract(files['shader'],'shader','phsad_zero');base_model=extract(files['model'],'model','wildcat');friend=extract(files['enemy'],'enemy','phsad_p38_test')
for name,id,tex,side,role,span in planes:
 if name in ['a6','p38']:
  modelname='phsad_zero_model' if name=='a6' else 'phsad_p38_model'
 else:
  lines=(root/f'ship-{id}-source.obj').read_text().splitlines();v=[list(map(float,l.split()[1:])) for l in lines if l.startswith('v ')];lo=[min(a[i] for a in v) for i in range(3)];hi=[max(a[i] for a in v) for i in range(3)];center=[(lo[i]+hi[i])/2 for i in range(3)];scale=span/(hi[0]-lo[0]);out=[]
  for l in lines:
   if l.startswith('v '):
    a=l.split();w=list(map(float,a[1:4]));l='v '+' '.join(str((w[i]-center[i])*scale) for i in range(3))
   if l.startswith('vt '):
    a=l.split();l='vt '+' '.join(str(float(x) if math.isfinite(float(x)) else 0) for x in a[1:3])
   out.append(l)
  obj=root/f'air-{name}.obj';obj.write_text('\n'.join(out)+'\n');subprocess.run(['node',str(root/'to-x.js'),str(obj),str(models/f'air_{name}.x')],check=True,stdout=subprocess.DEVNULL)
  Image.open(f'E:/PHmod/AllData/{tex}.DDS').convert('RGB').save(textures/f'air_{name}.bmp');shader=replacefield(base_shader,'name','air_'+name+'_shader').replace('phsad_84.bmp',f'air_{name}.bmp');files['shader']+='\n\n'+shader
  modelname='air_'+name+'_model';model=replacefield(base_model,'name',modelname);model=re.sub(r'(mesh_lod_(?:high|medium|low)\s*=\s*)"[^"]+"',lambda m:m.group(1)+'"resource\\\\models\\\\air_'+name+'.x"',model,count=3);model=re.sub(r'(string\s+shader\s*=\s*)"[^"]+"',lambda m:m.group(1)+'"air_'+name+'_shader"',model,count=1)
  pm=re.search(r'\tstruct mesh\s*=\s*\{\s*string\s+name\s*=\s*"prop";.*?\n\t\};',model,re.S);assert pm;prop=pm.group();pp=props.get(str(id),[]);parts=[]
  for i,p in enumerate(pp):
   x=0 if len(pp)==1 else p[0]*scale;y=(p[1]-center[1])*scale;z=(p[2]-center[2])*scale*.42
   part=replacefield(prop,'name','prop_'+str(i));part=re.sub(r'vec3\s+pos\s*=\s*\([^)]*\)',f'vec3 pos = ({x:.3f}, {y:.3f}, {z:.3f})',part,count=1);parts.append(part)
  model=model[:pm.start()]+'\n'.join(parts)+model[pm.end():];files['model']+='\n\n'+model
 if side=='friend': e=friend
 else:e=extract(files['enemy'],'enemy','val_3' if role=='bomber' else 'zero_3')
 e=replacefield(e,'name','air_'+name);e=replacefield(e,'model',modelname)
 if side=='friend' and role in ['bomber','torpedo']:e=replacefield(e,'weapon_secondary','phsad_friend_bomb' if role=='bomber' else 'phsad_friend_air_torpedo')
 files['enemy']+='\n\n'+e;print(name,side,role)
# Provide a Japanese torpedo-armed G4M variant.
e=extract(files['enemy'],'enemy','air_g4');e=replacefield(e,'name','air_g4_torpedo');e=replacefield(e,'weapon_secondary','enemy_air_torpedo');files['enemy']+='\n\n'+e
# Boat uses the native water-torpedo weapon experimentally.
s=files['enemy'];pat=r'struct enemy\s*=\s*\{\s*string\s+name\s*=\s*"fleet_torpedo_boat";.*?(?=\nstruct enemy\s*=|\Z)';m=re.search(pat,s,re.S);assert m;c=replacefield(m.group(),'weapon_primary','enemy_water_torpedo');files['enemy']=s[:m.start()]+c+s[m.end():]
for name,s in files.items():(data/f'{name}.dat').write_text(s.rstrip()+'\n',encoding='latin1')
p=data/'area_leyte_terrain_test.dat';s=p.read_text(encoding='latin1');ls=[l for l in s.splitlines() if not (l.startswith('event_add_entity:') or l.startswith('event_add_entity3:')) or re.match(r'^event_add_entity:\s+\S+\s+friend\s+(?:sky_\w+|water|player_ship)\s', l)];events=['event_add_entity: 0.0 enemy fleet_yamato fleet_start_yamato','event_add_entity: 0.0 friend fleet_yorktown fleet_start_yorktown','event_add_entity: 0.0 enemy fleet_torpedo_boat fleet_start_torpedo_boat'];paths=['FrPa01a','FrPa01b','FrPa01c','FrPa01d','FrPa02a','FrPa02b','FrPa02c','FrPa02d','FrPa03a','FrPa03b','FrPa03c','FrPa03d','FrPa05a','FrPa05b','FrPa05c'];allplanes=planes+[('g4_torpedo',12,113,'enemy','torpedo',75)]
for i,(name,id,tex,side,role,span) in enumerate(allplanes):events.append(f'event_add_entity3: {1+i*.3:.2f} {side} air_{name} {paths[i%len(paths)]} f0 {i+1}')
i=next(i for i,l in enumerate(ls) if l.startswith('event_text:'));ls[i:i]=events;ls=[l.replace('PHSAD SHIP FLEET TEST','PHSAD AIRCRAFT TEST') for l in ls];p.write_text('\n'.join(ls)+'\n',encoding='latin1')
