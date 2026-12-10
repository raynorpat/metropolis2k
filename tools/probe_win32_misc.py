"""Check MISC native-field assignments against original x86 instructions.

Only 00428218..004289F6 (after RLE/byte-swap/version validation, before free)
runs. Four text/menu/audio callees are stubbed. This does NOT capture the full
post-load city; real initialization and pass oracles are M1-05 work.
Optional dependencies: pefile and Unicorn.
"""

import argparse
import csv
from dataclasses import dataclass
import hashlib
import itertools
import json
from pathlib import Path
import random
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP

from probe_win32_dispatch import HASH, put, resolve

APP, BUFFER, FRAME = 0x4b6a70, 0x3001000, 0x2008000
START, STOP = 0x428218, 0x4289f6


@dataclass(frozen=True)
class Field:
    name: str
    word: int
    destination: int
    bits: int = 32
    indirect: bool = False
    offset: int = 0
    shape: tuple = (1,)
    source_strides: tuple = (1,)
    native_strides: tuple = (4,)
    transform: str = "low-bits"

    def elements(self):
        for coordinate in itertools.product(*(range(n) for n in self.shape)):
            source = self.word + sum(i * stride for i, stride in zip(coordinate, self.source_strides))
            offset = self.offset + sum(i * stride for i, stride in zip(coordinate, self.native_strides))
            yield source, offset


def fields():
    result = []
    scalar = [
        (1,0x4b302c,16,'city_mode'), (2,0x4b202c,16,'rotation'),
        (3,0x4b31f4,16,'base_year'), (4,0x4b3a04,32,'elapsed_steps'),
        (5,0x4b3044,32,'treasury'), (6,0x4b50e8,32,'bond_count'),
        (7,0x4b4004,16,'difficulty'), (8,0x4b3c10,16,'milestone_index'),
        (9,0x4b30d0,32,'native_004B30D0'), (10,0x4b3040,32,'land_value_sum'),
        (11,0x4b4054,32,'crime_sum'), (12,0x4b52f4,32,'traffic_sum'),
        (13,0x4b5510,32,'pollution_sum'), (14,0x4b3928,32,'native_004B3928'),
        (15,0x4b3c18,32,'native_004B3C18'), (16,0x4b31f0,32,'population_accumulator'),
        (17,0x4b4060,32,'native_004B4060'), (18,0x4b4010,32,'native_004B4010'),
        (19,0x4b50b4,32,'native_004B50B4'), (20,0x4b3528,32,'regional_quantity_a'),
        (21,0x4b3c14,32,'regional_quantity_b'), (22,0x4b3538,16,'native_004B3538'),
        (23,0x4b2dbc,16,'native_004B2DBC'), (24,0x4b39e0,8,'weather_support_a'),
        (25,0x4b3a0c,8,'weather_support_b'), (26,0x4b3fd4,8,'weather_support_c'),
        (27,0x4b400c,8,'weather_state'), (28,0x4b3020,16,'pending_event'),
        (29,0x4b2d94,32,'native_004B2D94'), (30,0x4d18b4,32,'loaded_option_30'),
        (911,0x4b392c,32,'settlement_latch'), (912,0x4b3418,16,'native_004B3418'),
        (913,0x4b20c0,32,'native_004B20C0'), (914,0x4b3ff8,32,'native_004B3FF8'),
        (915,0x4b50e4,8,'special_area_state'), (1000,0x4b3640,32,'policy_bits'),
        (1001,0x4b31f8,32,'native_004B31F8'), (1018,0x4b301c,16,'native_004B301C'),
        (1019,APP+0x304,16,'speed'), (1020,0x4b50b0,32,'automatic_budget'),
        (1021,0x4b31d8,32,'auto_goto'), (1022,APP+0x1e0,32,'sound_option'),
        (1023,APP+0x1dc,32,'music_option'), (1024,0x4b50d4,32,'automatic_event_suppression'),
        (1025,0x4b3fd0,32,'newspaper_subscription'), (1026,0x4b50bc,32,'newspaper_extra_option'),
        (1027,0x4b3408,16,'newspaper_selection'), (1029,0x4b08b8,16,'viewport_zoom'),
        (1030,0x4b4058,16,'center_x'), (1031,0x4b405c,16,'center_y'),
        (1032,0x4b20c4,32,'native_004B20C4'), (1033,0x4b39dc,16,'native_004B39DC'),
        (1034,0x4b50e0,16,'native_004B50E0'), (1035,0x4b3674,32,'population'),
        (1036,0x4b2de8,16,'economy_cycle'), (1037,0x4b2028,16,'native_004B2028'),
        (1038,0x4b3030,16,'native_004B3030'), (1039,0x4b2ddc,16,'native_004B2DDC'),
        (1040,0x4b341c,16,'native_004B341C'), (1041,0x4b353c,16,'last_event'),
        (1042,0x4b2ae8,32,'active_event'), (1043,0x4b3fdc,16,'water_capacity_predicate'),
    ]
    result.extend(Field(name,word,destination,bits,
                        transform='sign-extend-16' if word==30 else 'low-bits')
                  for word,destination,bits,name in scalar)
    for name,word,destination,count,stride,bits in [
        ('regional_a',31,0x4b20b4,20,3,32), ('regional_b',32,0x4b20bc,20,3,32),
        ('regional_c',33,0x4b3670,20,3,32), ('demand_a',91,0x4b2ff4,11,3,16),
        ('demand_b',92,0x4b3fe0,11,3,16), ('demand_c',93,0x4b3ff0,11,3,32),
        ('building_counts',124,0x4b30c8,256,1,16), ('scan_totals',380,0x4b3028,8,1,32),
        ('neighbor_kind',438,0x4b50dc,4,4,16), ('neighbor_a',439,0x4b3910,4,4,32),
        ('neighbor_b',440,0x4b3404,4,4,32), ('neighbor_c',441,0x4b352c,4,4,32),
        ('sector_counts',1002,0x4b3534,16,1,16),
    ]:
        result.append(Field(name,word,destination,bits,True,shape=(count,),
                            source_strides=(stride,),native_strides=(bits//8,)))
    for name,word,destination,count in [
        ('bond_records',388,0x4b2af0,50), ('availability_a',454,0x4b54f8,8),
        ('availability_years',462,0x4b4030,17)]:
        result.append(Field(name,word,destination,16,shape=(count,),native_strides=(2,)))
    for name,word,offset in [('account_current',479,0x60),('account_rate',480,0x64),
                             ('account_accrual',481,0x68)]:
        result.append(Field(name,word,0x4b50cc,32,True,offset,(16,),(27,),(0x70,)))
    for name,word,offset in [('account_history_a',482,0),('account_history_b',483,0x30)]:
        result.append(Field(name,word,0x4b50cc,32,True,offset,(16,12),(27,2),(0x70,4)))
    for column in range(5):
        result.append(Field(f'article_{column}',916+column,0x4b3924,8,True,column,(6,),(5,),(5,)))
    for column in range(6):
        result.append(Field(f'notice_{column}',946+column,0x4b2dc0,16 if column<2 else 8,
                            True,(0,2,4,5,6,7)[column],(9,),(6,),(8,)))
    # Duplicate destinations are not duplicate source fields: speed is saved
    # into both current and remembered slots, and packed viewport has two outputs.
    result.append(Field('remembered_speed',1019,APP+0x306,16))
    result.append(Field('view_x',1028,0x4b08b0,16,transform='packed-x'))
    result.append(Field('view_y',1028,0x4b08b4,16,transform='packed-y'))
    return result


def misc_bytes(city):
    payload=city.read_bytes()
    if payload[:4]!=b'FORM' or payload[8:12]!=b'SCDH':
        raise ValueError('expected FORM/SCDH city')
    position=12
    while position+8<=len(payload):
        size=int.from_bytes(payload[position+4:position+8],'big')
        data=payload[position+8:position+8+size]
        if len(data)!=size: raise ValueError('truncated chunk')
        if payload[position:position+4]==b'MISC':
            result=bytearray();index=0
            while index<len(data):
                control=data[index];index+=1
                if 1<=control<=127:
                    block=data[index:index+control]
                    if len(block)!=control:raise ValueError('truncated literal')
                    result.extend(block);index+=control
                elif control>=129:
                    if index==len(data):raise ValueError('truncated repeat')
                    result.extend([data[index]]*(control-127));index+=1
                else:raise ValueError('invalid RLE control')
            if len(result)!=4800:raise ValueError('unexpected MISC size')
            return bytes(result)
        position+=8+size
    raise ValueError('missing MISC')


def execute(pe, words, definitions):
    cpu=Uc(UC_ARCH_X86,UC_MODE_32)
    cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000,0x10000);cpu.mem_map(0x3000000,0x40000)
    cpu.mem_write(BUFFER,struct.pack('<1200I',*words));put(cpu,0x4cf178,BUFFER)
    put(cpu,FRAME-0x14,APP);cpu.reg_write(UC_X86_REG_EBP,FRAME);cpu.reg_write(UC_X86_REG_ESP,FRAME-0x80)
    pointers={};writes=[];calls=[]
    for f in definitions:
        if f.indirect and f.destination not in pointers:
            pointers[f.destination]=0x3010000+len(pointers)*0x1000
            put(cpu,f.destination,pointers[f.destination])
    def instruction(machine,address,size,data):
        if not START<=address<STOP:raise RuntimeError(f'assignment block escaped: {address:08X}')
        code=bytes(machine.mem_read(address,size))
        if code[:1]==b'\xe8':
            target=resolve(pe,address+5+struct.unpack('<i',code[1:5])[0])
            if target not in (0x406d3c,0x4796c0,0x423a44,0x4701a6):
                raise RuntimeError(f'unexpected callee {target:08X}')
            calls.append(f'{target:08X}')
            if target==0x406d3c:machine.reg_write(UC_X86_REG_ESP,machine.reg_read(UC_X86_REG_ESP)+4)
            machine.reg_write(UC_X86_REG_EIP,address+5)
    def written(machine,access,address,size,value,data):
        writes.append((address,size,machine.reg_read(UC_X86_REG_EIP)))
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(START,STOP,count=100000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP:raise RuntimeError('assignment instruction bound exceeded')
    sites={}
    for f in definitions:
        for word,offset in f.elements():
            address=(pointers[f.destination] if f.indirect else f.destination)+offset
            value=words[word];mask=(1<<f.bits)-1
            if f.transform=='sign-extend-16':
                value=value&0xffff
                if value>=0x8000:value-=0x10000
            if f.transform=='packed-x':value=64 if value&0xffff==0xffff else value&0x7f
            if f.transform=='packed-y':
                low=value&0xffff
                value=128 if low==0xffff else (low if low<0x8000 else low-0x10000)>>8
            actual=int.from_bytes(cpu.mem_read(address,f.bits//8),'little')
            if actual!=value&mask:raise AssertionError((f.name,word,hex(address),actual,value&mask))
            observed=[site for at,width,site in writes if at==address and width==f.bits//8]
            if not observed:raise AssertionError(('missing original write',f.name,word))
            sites.setdefault(f.name,set()).update(observed)
    return {name:sorted(f'{site:08X}' for site in values) for name,values in sites.items()},calls


def main(exe,city,out):
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('expected original Win95 simdemo.exe SHA-256')
    pe=pefile.PE(data=payload);definitions=fields();raw=misc_bytes(city);words=list(struct.unpack('>1200I',raw))
    if words[0]!=0x122:raise ValueError('expected MISC version0x122')
    consumed={word for f in definitions for word,_ in f.elements()}
    assert consumed==set(range(1,1044))
    cases=[('demo',words)]
    boundary=words.copy()
    boundary[30]=0x8000
    boundary[1028]=0xffff
    cases.append(('signed-short-and-viewport-sentinel',boundary))
    for seed in (71,947):
        rng=random.Random(seed);pattern=[rng.getrandbits(32) for _ in range(1200)];pattern[0]=0x122
        cases.append((f'pattern-{seed}',pattern))
    sites={};call_sets={}
    for label,values in cases:
        observed,calls=execute(pe,values,definitions);call_sets[label]=calls
        for name,addresses in observed.items():sites.setdefault(name,set()).update(addresses)
    out.mkdir(parents=True,exist_ok=True)
    manifest={'binary_sha256':HASH,'city_sha256':hashlib.sha256(city.read_bytes()).hexdigest(),
              'scope':'native assignment block only; decoded words supplied; UI/text/audio callbacks stubbed; not full post-load state',
              'verified_word_range':[1,1043],'unconsumed_word_range':[1044,1199],
              'patterns':[name for name,_ in cases],'stubbed_calls':call_sets}
    (out/'verification.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
    with (out/'field-bindings.tsv').open('w',encoding='utf-8',newline='') as stream:
        writer=csv.writer(stream,delimiter='\t',lineterminator='\n')
        writer.writerow(['field','misc_word','native_destination','bits','indirect','offset_bytes','shape','source_strides_words','native_strides_bytes','transform','write_sites'])
        for f in sorted(definitions,key=lambda x:(x.word,x.name)):
            writer.writerow([f.name,f.word,f'{f.destination:08X}',f.bits,f.indirect,f.offset,
                             'x'.join(map(str,f.shape)),','.join(map(str,f.source_strides)),
                             ','.join(map(str,f.native_strides)),f.transform,','.join(sorted(sites[f.name]))])
    print(f'Verified {len(definitions)} field groups covering MISC words1..1043 using demo, boundary case and two independent bit patterns; wrote {out}')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--city',type=Path,required=True)
    parser.add_argument('--out',type=Path,required=True);args=parser.parse_args()
    main(args.exe,args.city,args.out)
