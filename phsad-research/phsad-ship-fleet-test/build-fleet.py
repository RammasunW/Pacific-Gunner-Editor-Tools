from pathlib import Path
from PIL import Image
import re,subprocess,math
r=Path('phsad-model-research'); game=Path('phsad-ship-fleet-test/game');data=game/'Resource/data'; models=game/'Resource/models';textures=game/'Resource/textures'
ships=[('akagi',29,'enemy','carrier',87,900),('kaga',34,'enemy','carrier',122,900),('yamato',36,'enemy','battleship',176,800),('nagato',33,'enemy','battleship',135,800),('chokai',30,'enemy','cruiser',100,360),('yukikaze',38,'enemy','destroyer',179,490),('yorktown',37,'friend','carrier',178,900),('iowa',35,'friend','battleship',119,800),('indianapolis',31,'friend','cruiser',118,360),('johnston',32,'friend','destroyer',121,490),('torpedo_boat',39,'enemy','destroyer',147,150)]
def extract(s,kind,name):
 m=re.search(r'(?:^|\n)struct\s+'+kind+r'\s*=\s*\{\s*string\s+name\s*=\s*"'+re.escape(name)+r'";.*?(?=\nstruct\s+'+kind+r'\s*=|\Z)',s,re.S)
 if not m:raise ValueError((kind,name))
 return m.group().strip()
def rename(s,field,val):
 s,n=re.subn(r'(string\s+'+field+r'\s*=\s*)"[^"]+"',lambda m:m.group(1)+'"'+val+'"',s,count=1);assert n==1;return s
mp=data/'model.dat'; ms=mp.read_text(encoding='latin1'); ep=data/'enemy.dat';es=ep.read_text(encoding='latin1');fp=data/'friend.dat';fs=fp.read_text(encoding='latin1'); sp=data/'shader.dat';ss=sp.read_text(encoding='latin1');movep=data/'move.dat';moves=movep.read_text(encoding='latin1'); base_shader=extract(ss,'shader','phsad_zero');stock_model=extract(ms,'model','battleship'); events=[]
for i,(name,id,side,cls,tex,size) in enumerate(ships):
 src=r/f'ship-{id}-source.obj';lines=src.read_text().splitlines();v=[list(map(float,l.split()[1:4])) for l in lines if l.startswith('v ')];assert v and all(math.isfinite(x) for a in v for x in a);lo=[min(a[k] for a in v) for k in range(3)];hi=[max(a[k] for a in v) for k in range(3)];turn=(hi[0]-lo[0])>(hi[2]-lo[2]);length=(hi[0]-lo[0]) if turn else (hi[2]-lo[2]);scale=size/length;cx=(lo[0]+hi[0])/2;cz=(lo[2]+hi[2])/2;out=[]
 for l in lines:
  if l.startswith('v ') or (turn and l.startswith('vn ')):
   a=l.split();x,y,z=map(float,a[1:4]);isv=a[0]=='v'
   if isv:x=(x-cx)*scale;y=(y-lo[1])*scale-5;z=(z-cz)*scale
   if turn:x,z=-z,x
   l=a[0]+' '+' '.join(map(str,(x,y,z)))
  if l.startswith('vt '):
   a=l.split();l='vt '+' '.join(str(float(x) if math.isfinite(float(x)) else 0.0) for x in a[1:3])
  out.append(l)
 obj=r/f'fleet-{name}.obj';obj.write_text('\n'.join(out)+'\n');subprocess.run(['node',str(r/'to-x.js'),str(obj),str(models/f'fleet_{name}.x')],check=True,stdout=subprocess.DEVNULL)
 Image.open(f'E:/PHmod/AllData/{tex}.DDS').convert('RGB').save(textures/f'fleet_{name}.bmp')
 sh=rename(base_shader,'name',f'fleet_{name}_shader').replace('phsad_84.bmp',f'fleet_{name}.bmp');ss+='\n\n'+sh
 model=rename(stock_model,'name',f'fleet_{name}_model');model=re.sub(r'(mesh_lod_(?:high|medium|low)\s*=\s*)"[^"]+"',lambda m:m.group(1)+'"resource\\\\models\\\\fleet_'+name+'.x"',model);model=re.sub(r'(string\s+shader\s*=\s*)"[^"]+"',lambda m:m.group(1)+'"fleet_'+name+'_shader"',model,count=1);ms+='\n\n'+model
 source=('j_' if side=='enemy' else 'a_')+cls;pool=es if side=='enemy' else fs;entity=rename(extract(pool,side,source),'name','fleet_'+name);entity=rename(entity,'model','fleet_'+name+'_model')
 if side=='enemy':es+='\n\n'+entity
 else:fs+='\n\n'+entity
 x=(i%4-1.5)*1300;z=1600+(i//4)*1500;move='fleet_start_'+name;moves+='\nstruct move =\n{\n string name = "'+move+'";\n string type = "float";\n vec3 pos = ('+str(x)+', 0.0, '+str(z)+');\n vec3 ang = (0.0, 0.0, 0.0);\n};\n';events.append('event_add_entity: 0.0 '+side+' fleet_'+name+' '+move);print(name,'vertices',len(v),'scale',round(scale,3),'side/class',side,cls)
for p,s in [(mp,ms),(ep,es),(fp,fs),(sp,ss),(movep,moves)]:p.write_text(s.rstrip()+'\n',encoding='latin1')
p=data/'area_leyte_terrain_test.dat';s=p.read_text(encoding='latin1');lines=s.splitlines();lines=[l for l in lines if not (l.startswith('event_add_entity:') or l.startswith('event_add_entity3:')) or re.match(r'^event_add_entity:\s+\S+\s+friend\s+(?:sky_\w+|water|player_ship)\s', l)];idx=next(i for i,l in enumerate(lines) if l.startswith('event_text:'));lines[idx:idx]=events;lines=[l.replace('FRIENDLY AIRCRAFT COMBAT TEST','PHSAD SHIP FLEET TEST') for l in lines];p.write_text('\n'.join(lines)+'\n',encoding='latin1')
