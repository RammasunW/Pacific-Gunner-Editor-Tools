from pathlib import Path
import re
base=Path('phsad-model-research/game/Resource/data');stock=Path(r'C:\Users\XYZ\Documents\ChatGPT\reSunshine\friendly-plane-combat-test\game\Resource\data')
def pattern(kind,name):return re.compile(r'(?:^|\n)struct\s+'+kind+r'\s*=\s*\{\s*string\s+name\s*=\s*"'+re.escape(name)+r'";.*?(?=\nstruct\s+'+kind+r'\s*=|\Z)',re.S)
def get(s,kind,name):
 m=pattern(kind,name).search(s)
 if not m:raise ValueError((kind,name))
 return m.group().lstrip('\n')
def replace(s,kind,name,block):
 p=pattern(kind,name);m=p.search(s)
 if not m:raise ValueError((kind,name))
 return s[:m.start()]+('\n' if s[m.start():].startswith('\n') else '')+block.rstrip()+'\n'+s[m.end():].lstrip('\n')
def rename(block,old,new):
 b,n=re.subn(r'(string\s+name\s*=\s*)"'+re.escape(old)+r'"',lambda m:m.group(1)+'"'+new+'"',block,count=1);assert n==1;return b
def remodel(block,new):
 b,n=re.subn(r'(string\s+model\s*=\s*)"[^"]+"',lambda m:m.group(1)+'"'+new+'"',block,count=1);assert n==1;return b
p=base/'model.dat';s=p.read_text(encoding='latin1');orig=(stock/'model.dat').read_text(encoding='latin1');pairs=[('wildcat','phsad_p38_model'),('zero','phsad_zero_model'),('battleship','phsad_iowa_model'),('j_cruiser','phsad_yamato_model')];copies=[]
for old,new in pairs:copies.append(rename(get(s,'model',old),old,new));s=replace(s,'model',old,get(orig,'model',old))
s=s.rstrip()+'\n\n'+'\n\n'.join(copies)+'\n';p.write_text(s,encoding='latin1')
p=base/'enemy.dat';s=p.read_text(encoding='latin1');orig=(stock/'enemy.dat').read_text(encoding='latin1');copies=[]
for old,new,model in [('wildcat_test','phsad_p38_test','phsad_p38_model'),('zero_3','phsad_zero_test','phsad_zero_model'),('j_cruiser','phsad_yamato_test','phsad_yamato_model')]:copies.append(remodel(rename(get(s,'enemy',old),old,new),model))
s=replace(s,'enemy','j_cruiser',get(orig,'enemy','j_cruiser'));s=s.rstrip()+'\n\n'+'\n\n'.join(copies)+'\n';p.write_text(s,encoding='latin1')
p=base/'friend.dat';s=p.read_text(encoding='latin1');c=remodel(rename(get(s,'friend','a_battleship'),'a_battleship','phsad_iowa_test'),'phsad_iowa_model');s=s.rstrip()+'\n\n'+c+'\n';p.write_text(s,encoding='latin1')
p=base/'area_leyte_terrain_test.dat';s=p.read_text(encoding='latin1');s=s.replace('enemy j_cruiser ellipse_ship_start','enemy phsad_yamato_test ellipse_ship_start').replace('friend a_battleship phsad_iowa_start','friend phsad_iowa_test phsad_iowa_start').replace('friend wildcat_test ','friend phsad_p38_test ').replace('enemy zero_3 ','enemy phsad_zero_test ');p.write_text(s,encoding='latin1')
print('Created four models and four entities; restored stock definitions; updated scenario.')
