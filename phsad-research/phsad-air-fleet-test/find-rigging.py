from pathlib import Path
import json,struct
spec={'b17':(6,'Nodes_High_H_Fuselage',0,'long'),'g4':(12,'Nodes_High_H_Fuselage',2,'long'),'g8':(13,'Nodes_High_H_Fuselage',3,'long'),'ki21':(15,'Nodes_High_H_Fuselage',1,'long'),'ki45':(19,'Nodes_High_H_Fuselage',3,'all'),'ki84':(21,'Nodes_High_H_Fuselage',2,'all'),'p47':(25,'Nodes_High_H_Fuselage',2,'all'),'p61':(26,'Nodes_High_Fuselage',6,'all'),'tbf':(27,'Nodes_High_H_Fuselage',1,'all')}
res={}
for name,(id,node,sub,rule) in spec.items():
 meta=json.loads(Path(f'phsad-model-research/materials-{id}.json').read_text());v=[];cur='';steps=[];i=0;hits=[]
 for l in Path(f'phsad-model-research/air-{name}.obj').read_text().splitlines():
  if l.startswith('o '):
   cur=l[2:];steps=[];i=0;refs=meta.get(cur,{})
   if refs:
    geo=next(iter(refs.values()))['geo'];b=Path(f'E:/PHmod/AllData/{id}/{geo}.W2G').read_bytes();o=32
    for j in range(struct.unpack_from('<I',b,28)[0]):
     flag,n,a,c=struct.unpack_from('<4I',b,o+4);steps.extend([j]*(c//3));o+=44+n*(32 if flag&256 else 24)+2*(a+c)
  elif l.startswith('v '):v.append(list(map(float,l.split()[1:4])))
  elif l.startswith('f '):
   tri=tuple(int(x.split('/')[0])-1 for x in l.split()[1:]);j=steps[i] if i<len(steps) else -1;i+=1
   if cur!=node or j!=sub:continue
   vv=[v[k] for k in tri];d=[max(a[k] for a in vv)-min(a[k] for a in vv) for k in range(3)]
   if rule=='all' or (d[0]<.5 and d[1]>3 and d[2]>8):hits.append(tri)
 assert hits,(name,node,sub);res[name]=hits;print(name,len(hits))
Path('phsad-air-fleet-test/rigging-triangles.json').write_text(json.dumps(res,indent=2))
