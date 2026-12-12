"""Actual00429D26 zone8/9 through next tile, with real placement and creation."""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from probe_win32_special_zone import fixture as placement_fixture,execute,HASH

CASES=786
AIR_SEEDS=(0,149,159,190,371,543,735,3,1,2,4,11,21,31,32767,65535)
SEA_SEEDS=(0,2,11,21,31,3,1,4,7,10,100,32767,65535,159,149,735)

def counts(case):
    c=[0]*256
    if 1<=case<=9:
        c[0xdd]=c[0xde]=25;c[0xe1]=5 if case>=2 else 0;c[0xea]=5 if case>=3 else 0;c[0xe6]=10 if case>=4 else 0;c[0xe4]=20 if case>=5 else 0;c[0xe5]=20 if case>=6 else 0;c[0xf6]=40 if case>=7 else 0
        if case>=8:c[0xee]=40 if case==8 else 44
    elif 10<=case<=16:
        c[0xdd]=c[0xde]=-25;c[0xee]=-44;c[0xe1]=-6 if case==10 else -5;c[0xea]=-6 if case==11 else -5;c[0xe6]=-11 if case==12 else -10;c[0xe4]=-23 if case==13 else -21;c[0xe5]=-23 if case==14 else -21;c[0xf6]=-47 if case==15 else -43
    elif case==17:c[0xdd]=c[0xde]=c[0xe1]=32767;c[0xea]=-32768
    elif case==18:c[0xdd]=c[0xde]=c[0xee]=-32768
    elif case==19:c[0xdd]=-32768;c[0xde]=32767;c[0xee]=-4;c[0xe1]=-32768
    if 20<=case<=23:
        c[0xe0]=10;c[0xf2]=40 if case==20 else 36;c[0xf0]=36 if case==21 else 40;c[0xe3]=27 if case==22 else 30
    elif 24<=case<=27:
        c[0xe0]=-10;c[0xf2]=-43 if case==24 else -47;c[0xf0]=-47 if case==25 else -43;c[0xe3]=-35 if case==26 else -32
    elif case==28:c[0xe0]=32767;c[0xf2]=-32768;c[0xf0]=32767
    elif case==29:c[0xe0]=-32768;c[0xf2]=32767
    elif case==30:c[0xe0]=-1;c[0xf2]=-5;c[0xf0]=-7;c[0xe3]=-5
    elif case==31:c[0xdd]=-11;c[0xde]=7;c[0xee]=-4;c[0xe0]=-10;c[0xf2]=-47;c[0xf0]=-43;c[0xe3]=-35
    return tuple(v&65535 for v in c)

def fixture(profile):
    if profile>=784:
        f=fixture(256);f['seed']=533 if profile==784 else 2483;return f
    if profile>=780:
        f=fixture(profile%4);c=[0]*256;c[0xee]=c[0xe1]=65535;f['normal_counts']=tuple(c);return f
    if profile>=768:
        f=fixture(68+profile%4 if profile<776 else 212+(profile-776)//2*8)
        if profile<776:
            c=list(f['normal_counts']);c[0xe1]=32767;c[0xea]=32767 if profile<772 else 32768
            if profile>=772:c[0xdd]=c[0xde]=(-25)&65535;c[0xee]=(-44)&65535;c[0xe6]=(-11)&65535
            f['normal_counts']=tuple(c)
        else:
            planes=list(f['planes']);plane=bytearray(planes[2] if profile%2==0 else planes[0]);plane[16*128+28]=8 if profile%2==0 else 0xdd;planes[2 if profile%2==0 else 0]=bytes(plane);f['planes']=tuple(planes)
        return f
    base=1184+profile%32;f=placement_fixture(base)
    if profile<256:zone=8+profile//128;case=profile//4%32;shape=profile%4;seed=3;entity=False
    else:
        j=(profile-256)%256;zone=8+(profile-256)//256;case=0;shape=j//16;seed=(AIR_SEEDS if zone==8 else SEA_SEEDS)[j%16];entity=True
    planes=list(f['planes']);build=bytearray(planes[0]);flags=bytearray(planes[1]);zones=bytearray([zone]*16384);alt=bytearray(planes[3]);terrain=bytearray(16384);text=bytearray(planes[6])
    x,y=(16,28) if not entity and shape==2 else (17,29)
    for i in range(16384):flags[i]&=~0x40
    if not entity:
        if shape!=3:flags[(x-1)*128+y]|=0x40
        if shape==1:build[16*128+28]=5
        if shape==2:
            for k in range(1,6):flags[(x+k)*128+y]=4
            struct.pack_into('<H',alt,((x+5)*128+y)*2,5|(7<<5))
    else:
        build[x*128+y]=(0xdd if zone==8 else 0xe0) if shape!=5 else 0xe1
        flags[x*128+y]=(0x40 if shape not in (4,12) else 0)|(shape%4*2)
        if shape!=12:flags[(x-1)*128+y]|=0x40
        if shape==7:text[x*128+y]=201
        if shape==15:zones[x*128+y]|=0xa0
        if shape!=10:
            for side in range(4):
                for v in (17,93):
                    a,b=((2,v),(126,v),(v,2),(v,126))[side];terrain[a*128+b]=0x10
                if shape==7:
                    a,b=((2,93),(126,93),(93,2),(93,126))[side];text[a*128+b]=201
    things=bytearray((i*37+profile*11)&255 for i in range(480))
    for i in range(40):things[i*12]=1
    things[0]=0
    if shape!=6 or not entity:things[(1+profile%39)*12]=0;things[39*12]=0
    words=[0,0,0,0]
    if entity and shape==8:words[:3]=[2,1,1]
    if entity and shape==9:words[3]=1
    if entity and shape==11:words[:3]=[65535]*3
    f.update(x=x,y=y,zone=zone,port_growth=True,base=base,geometry_profile=base,normal_counts=counts(case),sectors=tuple((65535+i)&65535 for i in range(16)),
        seed=seed,shape=shape,counter_case=case,entity=entity,things=bytes(things),vehicle_words=words,timer=0xabcdef01,ship=(-123,456),
        upper=[0,20,12]+[0]*14,lower=[0,8,9]+[0]*14,half=[0,9,7]+[0]*14)
    planes[0],planes[1],planes[2],planes[3],planes[4],planes[6]=bytes(build),bytes(flags),bytes(zones),bytes(alt),bytes(terrain),bytes(text);f['planes']=tuple(planes)
    return f

def validate(rows):
    selected={r['attempts'][0]['building'] for r in rows if r['attempts']}
    if selected!={0xdd,0xe0,0xe1,0xe3,0xe4,0xe5,0xe6,0xea,0xee,0xf0,0xf2,0xf6}:raise RuntimeError(f'port selection coverage {selected}')
    reached={c[0] for r in rows for c in r['creations']}
    if reached!={0x4448e9,0x444c3e,0x444d8a}:raise RuntimeError('port creation coverage')
    if not any([a['building'] for a in r['attempts']]==[0xe3,0xe3] for r in rows):raise RuntimeError('duplicate E3 fallback missing')
    if not any(len(r['attempts'])==2 and r['attempts'][1]['accepted'] for r in rows):raise RuntimeError('successful fallback missing')
    if not any(r['sounds'] for r in rows) or not any(r['invalidations'] for r in rows):raise RuntimeError('composed effects missing')
    for primary in (0xe0,0xf0,0xf2):
        if not any(len(r['attempts'])==2 and r['attempts'][0]['building']==primary and r['attempts'][1]['accepted'] for r in rows):raise RuntimeError('successful fallback discriminator missing')
    if any(r['attempts'][0]['building']!=0xe6 for r in rows[768:772]) or any(r['attempts'][0]['building']!=0xea for r in rows[772:776]):raise RuntimeError('widened doubling discriminator missing')
    if any(r['attempts'][0]['building']!=0xdd for r in rows[780:784]):raise RuntimeError('EE signed division discriminator missing')
    if rows[784]['creations'][0][0]!=0x444c3e or rows[785]['creations'][0][0]!=0x4448e9:raise RuntimeError('helicopter cutoff discriminator missing')
    for r in rows:
        if len(r['attempts'])>2 or (len(r['attempts'])==2 and (r['attempts'][0]['accepted'] or r['attempts'][1]['building']!=0xe3)):raise RuntimeError('fallback acceptance changed')
        if r['attempts'] and r['creations']:raise RuntimeError('placement/creation alternatives mixed')

def expected_header(rows):
    header='// Actual00429D26 zone8/9 with numeric children; probe_win32_port_growth.py.\n#pragma once\nstruct PortGrowthExpected{unsigned hash,draws,primary,fallback,invalidations,sounds;};\ninline constexpr PortGrowthExpected portGrowthExpected[]={\n'
    return header+'\n'.join('{'+f'{hex(r["hash"])}u,{r["draws"]},{r["attempts"][0]["building"] if r["attempts"] else 0},{r["attempts"][1]["building"] if len(r["attempts"])==2 else 0},{r["invalidations"]},{len(r["sounds"])}'+'},' for r in rows)+'\n};\n'

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'port-growth.json',out/'port-growth.bin',out/'port_growth_expected.h']
    if not out.is_relative_to(root) or any(not p.resolve().is_relative_to(root) or p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('unaliased output must remain under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);rows=[];packets=[];seen=set()
    for profile in range(CASES):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,visited=execute(pe,profile,fill,fixture(profile));seen.update(visited)
            if baseline is not None and (row,packet)!=baseline:raise RuntimeError(f'fill-dependent port profile{profile}')
            baseline=row,packet
        rows.append(row);packets.append(packet)
        if profile%128==127:print('Captured',profile+1,'port profiles',flush=True)
    validate(rows);out.mkdir(parents=True,exist_ok=True)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(seen)),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets));targets[2].write_text(expected_header(rows),encoding='utf-8')
    print(f'{CASES} parent profiles, four literal-packet/ordered-child fills, {len(seen)} instructions')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
