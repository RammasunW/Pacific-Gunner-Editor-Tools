"""Read aircraft route IDs and derive path names from the selected game EXE."""
import re
import struct
import math
from pathlib import Path

_NAME = re.compile(rb'[A-Za-z]{2}Pa\d{2}[a-d]')
# 32-bit executable compares a literal path name, then returns its numeric ID.
_COMPARE = re.compile(rb'\x68(.{4})\x8b[\x45\x4d\x55]\x08[\x50-\x52]\xe8.{4}\x83\xc4\x08\x85\xc0\x75[\x07\x0a]\xb8(.{4})', re.S)
_ZERO = re.compile(rb'\x68(.{4})\x8b[\x45\x4d\x55]\x08[\x50-\x52]\xe8.{4}\x83\xc4\x08\x85\xc0\x75\x07\x33\xc0', re.S)

def read_exe_path_names(path):
    try:
        b=Path(path).read_bytes()
        if b[:2]!=b'MZ':return {}
        pe=struct.unpack_from('<I',b,0x3c)[0]
        if b[pe:pe+4]!=b'PE\0\0':return {}
        sections=struct.unpack_from('<H',b,pe+6)[0];opt=pe+24;optsize=struct.unpack_from('<H',b,pe+20)[0]
        if struct.unpack_from('<H',b,opt)[0]!=0x10b:return {}
        image_base=struct.unpack_from('<I',b,opt+28)[0]; table=opt+optsize;entries=[]
        for i in range(sections):
            off=table+40*i;vsize,rva,rawsize,raw=struct.unpack_from('<IIII',b,off+8)
            entries.append((rva,rawsize,raw))
        def literal(address):
            rva=address-image_base
            for start,size,offset in entries:
                if start<=rva<start+size:
                    pos=offset+rva-start;return b[pos:pos+32].split(b'\0',1)[0]
            return b''
        result={}
        for match in _COMPARE.finditer(b):
            address=struct.unpack('<I',match.group(1))[0];number=struct.unpack('<I',match.group(2))[0]
            name=literal(address)
            if number<4096 and _NAME.fullmatch(name):
                if number in result and result[number]!=name.decode('ascii'):return {}
                result[number]=name.decode('ascii')
        for match in _ZERO.finditer(b):
            name=literal(struct.unpack('<I',match.group(1))[0])
            if _NAME.fullmatch(name):result[0]=name.decode('ascii')
        return result if len(result)>=100 else {}
    except (OSError,ValueError,struct.error,OverflowError):
        return {}

def game_path_names(game_dir):
    """Return only ID-name mappings that agree across recognized game EXEs."""
    mappings=[]
    for path in sorted(Path(game_dir).glob('*.exe')):
        mapping=read_exe_path_names(path)
        if mapping:mappings.append(mapping)
    if not mappings:return {},False
    ids=set().union(*mappings);agreed={};conflict=False
    for path_id in ids:
        names={m[path_id] for m in mappings if path_id in m}
        if len(names)==1:agreed[path_id]=names.pop()
        else:conflict=True
    return agreed,conflict

def read_aircraft_paths(path, include_transitions=False):
    """Read waypoints and optional path-switch commands following them."""
    target_points={};routes={};transitions={};section=None
    for line in Path(path).read_text(encoding='utf-8-sig').splitlines():
        line=line.strip()
        if not line or line.startswith((';','#')):continue
        if line=='targets:':section='targets';continue
        if line=='paths:':section='paths';continue
        if section=='targets' and line.startswith('target:'):
            fields=line.split()
            if len(fields)<5:raise ValueError('Incomplete aircraft target')
            target_points[int(fields[1])]=tuple(float(x) for x in fields[2:5])
        elif section=='paths' and line.startswith('path:'):
            match=re.match(r'path:\s*(\d+)\s+list:\s*(.*)',line)
            if not match:raise ValueError('Invalid aircraft path')
            path_id=int(match.group(1))
            if path_id in routes:raise ValueError(f'Duplicate path ID {path_id}')
            ids=[]; command=None; following=[]
            for part in match.group(2).split():
                if part.startswith((';','#')):break
                n=int(part)
                if command is None and n < 0:
                    command=n
                elif command is None:
                    ids.append(n)
                else:
                    following.append(n)
            routes[path_id]=ids
            if command in (-1,-2):
                transitions[path_id]=following[:2 if command == -1 else 1]
    return (target_points,routes,transitions) if include_transitions else (target_points,routes)

def enemy_aircraft_spawn(target, terrain_height, include_details=False):
    """Calculate the enemy-plane formation's initial reference position.

    terrain_height is the game's sampled ground height at the resulting x,z.
    Formation member offsets and later AI motion are intentionally not guessed.
    """
    x,y,z = map(float, target)
    distance = math.sqrt(x*x+y*y+z*z)
    if distance < 5000:
        scale = 5000 / (distance if distance else 1)
        x,y,z = x*scale,y*scale,z*scale
    y = min(y,1000.0)
    uncorrected_y = y
    ground = float(terrain_height(x,z))
    y = max(y,max(ground,0.0)+100.0)
    position = (x,y,z)
    if include_details:
        return position, uncorrected_y, ground
    return position

def resolve_aircraft_path(value, names, routes, original=None):
    """Resolve a displayed choice, numeric ID, or path name to a script name."""
    value=value.strip()
    if original and value.casefold()==original.casefold() and (not names or not routes):
        return original
    labeled=re.fullmatch(r'(.+?)\s+\(ID\s+(\d+)\)',value,re.I)
    if labeled:
        name,path_id=labeled.group(1),int(labeled.group(2))
        if names.get(path_id,'').casefold()!=name.casefold():
            raise ValueError('The aircraft path name and ID do not match this game.')
    elif value.isdecimal():
        path_id=int(value);name=names.get(path_id,'')
    else:
        matches=[(i,n) for i,n in names.items() if n.casefold()==value.casefold()]
        if len(matches)==1:path_id,name=matches[0]
        elif original and value==original:return original
        else:raise ValueError('Choose a path name or ID recognized by this game executable.')
    if not name:raise ValueError('This path ID has no name in the selected game executable.')
    if path_id not in routes:
        if original and name.casefold()==original.casefold():return original
        raise ValueError('This path ID is not in the loaded aircraft path file.')
    return name
