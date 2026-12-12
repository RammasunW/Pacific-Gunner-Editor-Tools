"""Import a viewer selection into the original-size Iwo test copy."""
from pathlib import Path
import argparse, hashlib, json, math, re, struct
from sea_depth import coastal_water_heights
from terrain_mesh import binary_mesh, cell_center as center, clone_block

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('selection', type=Path)
parser.add_argument('--terra-dir', required=True, type=Path, help='PHSaD directory containing regional .raw files')
parser.add_argument('--game-dir', type=Path, help='Pacific Gunner directory with Resource/data')
mode = parser.add_mutually_exclusive_group(required=True)
mode.add_argument('--dry-run', action='store_true')
mode.add_argument('--map-only', type=Path)
mode.add_argument('--package', type=Path)
mode.add_argument('--install-iwo-test', action='store_true')
args = parser.parse_args()
if (args.package or args.install_iwo_test) and args.game_dir is None:
    parser.error('--game-dir is required for package export and direct installation')
if args.game_dir is not None:
    data = args.game_dir / 'Resource/data'
    models = args.game_dir / 'Resource/models'

text=args.selection.read_text(encoding='utf-8-sig');obj=json.loads(text[text.index('{'):]);region=obj['region'];dims={'Hawaii':(720,480),'iwo':(60,240),'marianna':(240,960),'midway':(60,60),'okinawa':(240,180),'solomon':(960,600),'philipp':(660,1080)}
if region not in dims:raise ValueError('Unknown region')
w,h=dims[region];grid=obj['source_grid'];assert (grid['width'],grid['height'])==(w,h)
s=obj['selection'];x0,x1,y0,y1=(s[k] for k in ('column_start','column_end_exclusive','row_start','row_end_exclusive'))
if any(type(v)!=int for v in (x0,x1,y0,y1)) or not (0<=x0<x1<=w and 0<=y0<y1<=h) or x1-x0!=y1-y0 or x1-x0<2:raise ValueError('Expected a valid square selection at least 2 x 2 samples')
size=x1-x0; target=obj['target']
margin=obj.get('mesh_margin_samples',0)
if type(margin) is not int or margin<0 or margin>max(w,h):raise ValueError('mesh_margin_samples must be a nonnegative integer within the source grid')
left,right,top,bottom=min(margin,x0),min(margin,w-x1),min(margin,y0),min(margin,h-y1)
sx0,sx1,sy0,sy1=x0-left,x1+right,y0-top,y1+bottom
if target['width_game_units']!=10000 or target['height_game_units']!=10000:raise ValueError('Expected original-size 10,000 x 10,000 target')
if 'source_samples_per_axis' in target and target['source_samples_per_axis']!=size:raise ValueError('Selection size and target metadata differ')
spacing=10000/size; vertical_scale=1.0
raw=(args.terra_dir/(region+'.raw')).read_bytes();assert len(raw)==w*h*2;heights=struct.unpack('>'+str(w*h)+'h',raw)
sea=coastal_water_heights(heights,w,h,(sx0,sx1,sy0,sy1),spacing)
def sample(x,z):
 sx=(x0+x1-1)/2+x/spacing;sy=(y0+y1-1)/2-z/spacing;ix=math.floor(sx);iy=math.floor(sy);fx=sx-ix;fy=sy-iy
 def cell(a,b):
  a=max(sx0,min(sx1-1,a));b=max(sy0,min(sy1-1,b));index=b*w+a;v=heights[index];return sea[index] if v==-9999 else v
 return (cell(ix,iy)*(1-fx)*(1-fy)+cell(ix+1,iy)*fx*(1-fy)+cell(ix,iy+1)*(1-fx)*fy+cell(ix+1,iy+1)*fx*fy)
def tile(tx,tz):
 n=11;vertices=[];normals=[];uv=[];faces=[]
 for row in range(n):
  z=-5000+tz*5000+row*500
  for col in range(n):
   x=-5000+tx*5000+col*500;v=sample(x,z);dx=(sample(x+1,z)-sample(x-1,z))/2;dz=(sample(x,z+1)-sample(x,z-1))/2;l=math.sqrt(dx*dx+1+dz*dz)
   vertices.append((x,v,z));normals.append((-dx/l,1/l,-dz/l));uv.append((x/180,z/180))
   if row<n-1 and col<n-1:
    a=row*n+col;b=a+n;faces.extend(((a,b,b+1),(a,b+1,a+1)))
 return vertices,normals,uv,faces
meshes=[tile(x,z) for z in range(2) for x in range(2)]
for i in range(11):
 for attr in (0,1,2):
  assert meshes[0][attr][i*11+10]==meshes[1][attr][i*11]
  assert meshes[2][attr][i*11+10]==meshes[3][attr][i*11]
  assert meshes[0][attr][110+i]==meshes[2][attr][i]
  assert meshes[1][attr][110+i]==meshes[3][attr][i]
# Surround the four collision-area tiles with separate visual-only tiles.
# The shared boundaries and 500-unit maximum spacing preserve the central mesh.
def rectangle(xa,xb,za,zb):
 nx=max(1,math.ceil((xb-xa)/500));nz=max(1,math.ceil((zb-za)/500))
 vertices=[];normals=[];uv=[];faces=[]
 for r in range(nz+1):
  z=za+(zb-za)*r/nz
  for c in range(nx+1):
   x=xa+(xb-xa)*c/nx;v=sample(x,z);dx=(sample(x+1,z)-sample(x-1,z))/2;dz=(sample(x,z+1)-sample(x,z-1))/2;l=math.sqrt(dx*dx+1+dz*dz)
   vertices.append((x,v,z));normals.append((-dx/l,1/l,-dz/l));uv.append((x/180,z/180))
   if r<nz and c<nx:
    a=r*(nx+1)+c;b=a+nx+1;faces.extend(((a,b,b+1),(a,b+1,a+1)))
 return vertices,normals,uv,faces
xs=[-5000-left*spacing,-5000,5000,5000+right*spacing]
zs=[-5000-bottom*spacing,-5000,5000,5000+top*spacing]
for rz in range(3):
 for rx in range(3):
  if (rx,rz)==(1,1) or xs[rx]==xs[rx+1] or zs[rz]==zs[rz+1]:continue
  meshes.append(rectangle(xs[rx],xs[rx+1],zs[rz],zs[rz+1]))
# The engine renders each quad as two planar triangles, not the source's
# bilinear surface. Sample those actual triangle planes for gameplay heights.
# At the nominal outer edge, use the nearest mesh boundary; the game's own
# height lookup clamps positions beyond its grid as well.
vertices = {(round(x), round(z)): y for mesh in meshes[:4] for x,y,z in mesh[0]}
assert len(vertices) == 21*21

def visible_height(x,z):
 x=max(-5000,min(5000,x));z=max(-5000,min(5000,z))
 gx=(x+5000)/500;gz=(z+5000)/500
 col=min(19,int(gx));row=min(19,int(gz));u=gx-col;v=gz-row
 x0=-5000+500*col;z0=-5000+500*row
 a=vertices[(x0,z0)];b=vertices[(x0,z0+500)]
 c=vertices[(x0+500,z0+500)];d=vertices[(x0+500,z0)]
 if u<=v:
  return a+(b-a)*v+(c-b)*u
 return a+(c-d)*v+(d-a)*u

rows=[[round(visible_height(center(c),center(r))) for c in range(200)] for r in range(200)]
print('Source',region,'columns',x0,x1,'rows',y0,y1,'grid range',min(map(min,rows)),max(map(max,rows)),'horizontal spacing',spacing,'vertical scale',vertical_scale,'triangles',sum(len(m[3]) for m in meshes))
if args.dry_run:raise SystemExit(0)
map_text=''.join(' '.join(map(str,row))+'\n' for row in rows)+'end:\n'
if args.map_only:
 args.map_only.write_text(map_text,encoding='ascii',newline='')
 print('Saved heightmap:',args.map_only)
 raise SystemExit(0)
if args.package:
 out=args.package
 out.mkdir(parents=True,exist_ok=False)
 package_models=out/'Resource/models';package_data=out/'Resource/data';snippets=out/'snippets'
 for directory in (package_models,package_data,snippets):directory.mkdir(parents=True)
 digest=hashlib.sha256(f'{region}:{x0}:{x1}:{y0}:{y1}:{margin}'.encode('ascii')).hexdigest()[:8]
 prefix='phsad_'+digest; map_name=prefix+'.map';placement=prefix+'_origin'
 (package_data/map_name).write_text(map_text,encoding='ascii',newline='')
 model_source=(data/'model.dat').read_bytes().decode('latin-1');friend_source=(data/'friend.dat').read_bytes().decode('latin-1')
 model_blocks=[];friend_blocks=[];events=[]
 template='E_leyte_island' if re.search(r'name\s*=\s*"E_leyte_island"', model_source) else 'e_prl01'
 for i,mesh in enumerate(meshes):
  filename=f'{prefix}_{i}.x';entity=f'{prefix}_{i}'
  (package_models/filename).write_bytes(binary_mesh(*mesh))
  model=clone_block(model_source,'model',template,entity)
  model=re.sub(r'(mesh_lod_high\s*=\s*"[^"]*?)[^\\"]+\.x"',lambda match: match[1]+filename+'"', model)
  model=re.sub(r'(shader\s*=\s*")[^"]+(")',r'\1e_beach\2',model)
  friend=clone_block(friend_source,'friend',template,entity)
  model_blocks.append(model);friend_blocks.append(friend)
  events.append(f'event_add_entity: 0.0 friend {entity} {placement}')
 (snippets/'model-dat-append.txt').write_text('\n\n'.join(model_blocks)+'\n',encoding='latin-1',newline='')
 (snippets/'friend-dat-append.txt').write_text('\n\n'.join(friend_blocks)+'\n',encoding='latin-1',newline='')
 (snippets/'move-dat-append.txt').write_text('struct move =\n{\n    string name = "'+placement+'";\n    string type = "point";\n    vec3 pos = (0.0, 0.0, 0.0);\n    vec3 ang = (0.0, 0.0, 0.0);\n};\n',encoding='ascii')
 (snippets/'level-script-insert.txt').write_text('\n'.join(events)+'\n',encoding='ascii')
 (snippets/'map9-height-entry.txt').write_text('height: data\\\\'+map_name+'\n',encoding='ascii')
 (out/'selection.json').write_text(json.dumps(obj,indent=2)+'\n',encoding='utf-8')
 instructions=f"""PHSaD terrain asset package

This package contains a 200 x 200 heightmap, {len(meshes)} binary .x meshes, and snippets for the original-size Pacific Gunner data files. It does not modify your game. The collision grid covers only the central 10,000 x 10,000 units; the surrounding tiles are visual only. The game's out-of-bounds height lookup clamps to the grid edge and does not follow those tiles.

1. Copy all .x files from Resource/models into your game Resource/models folder. Copy Resource/data/{map_name} into your game Resource/data folder.
2. Append snippets/model-dat-append.txt to Resource/data/model.dat; append friend-dat-append.txt to friend.dat; append move-dat-append.txt to the move.dat used by the target level. Do not replace the entire files. If those names already exist, do not append duplicates.
3. Insert the lines in level-script-insert.txt near the other initial event_add_entity lines in your chosen level script. Keep your level's required player, gun, and other events. Use only one copy of each line.
4. In the matching map9.dat location, change the height: line to the line in map9-height-entry.txt. Leave the location's other settings intact. Back up your files and use a test copy.

The model definitions use the stock e_beach shader. PHSaD's -9999 water samples are assigned -50 next to land, transitioning smoothly to -400 over about 1500 game units, measured through water from the coast. Land samples are unchanged. All other raw height samples use 1 PHSaD unit = 1 Pacific Gunner unit, regardless of selection size, without a minimum land-height adjustment. The grid and mesh interpolate between samples; low coastal land can overlap the water surface and flicker. Terrain is derived from {region} columns [{x0},{x1}), rows [{y0},{y1}); one selected source cell covers approximately {spacing:.8g} game units. The .map gameplay heights are calculated from the matching four visible mesh triangles at each 50-unit grid cell center. The game still uses one stepped height per cell, so the visual surface and gameplay height can differ within a cell, particularly near shorelines. Interpolation and rounding can change heights by less than one unit at the sample centers. No PHSaD objects, textures, player or guns are included. The selected terrain may touch map edges. Test in game before relying on it.
"""
 (out/'README.txt').write_text(instructions,encoding='utf-8')
 print('Saved complete asset package:',out)
 raise SystemExit(0)
if not all((data / filename).is_file() for filename in ('area_leyte_terrain_test.dat','area_iwo_no_water.dat','model.dat','friend.dat','move.dat','map9.dat')):
    parser.error('--install-iwo-test requires the prepared Iwo test installation')
(data/'leyte_terrain.map').write_text(map_text,encoding='ascii',newline='')
for i,mesh in enumerate(meshes):(models/f'iwo_tile_{i}.x').write_bytes(binary_mesh(*mesh))
# Define the optional surrounding tiles once; later imports may use fewer.
for filename,kind in [('model.dat','model'),('friend.dat','friend')]:
 p=data/filename;t=p.read_bytes().decode('latin-1')
 for i in range(4,len(meshes)):
  name=f'E_iwo_tile_{i}'
  if not re.search(r'\bname\s*=\s*"'+re.escape(name)+r'"',t):
   block=clone_block(t,kind,'E_iwo_tile_0',name)
   if kind=='model':block=block.replace('iwo_tile_0.x',f'iwo_tile_{i}.x')
   t+='\r\n'+block+'\r\n'
 p.write_bytes(t.encode('latin-1'))
# Keep eight stations, but ensure each is above the selected terrain.
p=data/'move.dat';t=p.read_bytes().decode('latin-1')
for name in ('south','west','high','north','east','ne','nw','se'):
 pat=r'(string name = "ellipse_observer_'+name+r'";.*?vec3 pos = \()([^,]+),\s*([^,]+),\s*([^)]+)(\))'
 def adjust(m):
  x,z=float(m.group(2)),float(m.group(4));height=round(max(0,visible_height(x,z)))+300
  return m.group(1)+m.group(2)+', '+str(height)+', '+m.group(4)+m.group(5)
 t,n=re.subn(pat,adjust,t,flags=re.S);assert n==1,name
p.write_bytes(t.encode('latin-1'))
# Level scripts keep their established tile placement and omit the sky entity.
for filename in ('area_leyte_terrain_test.dat','area_iwo_no_water.dat'):
 p=data/filename;t=p.read_bytes().decode('latin-1');t=re.sub(r'^;?event_add_entity: 0\.0 friend sky_day origin\r?\n','',t,flags=re.M)
 t=re.sub(r'^event_add_entity: 0\.0 friend E_iwo_tile_(?:[4-9]|[1-9][0-9]+) origin\r?\n','',t,flags=re.M)
 if len(meshes)>4:
  anchor=r'(^event_add_entity: 0\.0 friend E_iwo_tile_3 origin\r?\n)'
  t,n=re.subn(anchor,lambda m:m.group(1)+''.join(f'event_add_entity: 0.0 friend E_iwo_tile_{i} origin\r\n' for i in range(4,len(meshes))),t,count=1,flags=re.M)
  if n!=1:raise ValueError('Could not find the fourth Iwo terrain tile in '+filename)
 p.write_bytes(t.encode('latin-1'))
# Give the two prepared level slots accurate names after each import.
p=data/'map9.dat';t=p.read_bytes().decode('latin-1')
for location,title in ((24,'PHSaD Terrain - Water Off'),(27,'PHSaD Terrain - Water On')):
 pattern=rf'(\[loc\] {location}\r?\nname: )[^\r\n]+'
 t,n=re.subn(pattern,lambda m:m.group(1)+title,t);assert n==1
p.write_bytes(t.encode('latin-1'))
(args.game_dir/'last-import.json').write_text(json.dumps(obj,indent=2)+'\n',encoding='utf-8')
print('Installed selected map into original-size Iwo test copy.')
