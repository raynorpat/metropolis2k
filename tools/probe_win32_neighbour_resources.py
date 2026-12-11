"""Compare portable string extraction with Windows LoadStringA, without executing the PE.

The module is opened with LOAD_LIBRARY_AS_DATAFILE. JSON contains identities and
hashes only; extracted game strings stay in memory.
"""
import argparse
import ctypes
from ctypes import wintypes
import hashlib
import json
from pathlib import Path
import struct

from extract_win32_rsrc import PEImage
from extract_win32_simulation_tables import EXE_HASH, neighbour_name_resources


def verify(exe):
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=EXE_HASH:
        raise ValueError('unsupported executable SHA-256')
    kernel=ctypes.WinDLL('kernel32',use_last_error=True)
    user=ctypes.WinDLL('user32',use_last_error=True)
    kernel.GetACP.restype=wintypes.UINT
    if kernel.GetACP()!=1252:raise ValueError('native comparison requires ANSI code page1252')
    kernel.LoadLibraryExW.argtypes=[wintypes.LPCWSTR,wintypes.HANDLE,wintypes.DWORD]
    kernel.LoadLibraryExW.restype=wintypes.HMODULE
    kernel.FreeLibrary.argtypes=[wintypes.HMODULE];kernel.FreeLibrary.restype=wintypes.BOOL
    user.LoadStringA.argtypes=[wintypes.HINSTANCE,wintypes.UINT,wintypes.LPSTR,ctypes.c_int]
    user.LoadStringA.restype=ctypes.c_int
    packed,metadata=neighbour_name_resources(PEImage(payload))
    expected={};offset=0
    while offset<len(packed):
        requested,length=struct.unpack_from('<IH',packed,offset);offset+=6
        expected[requested]=packed[offset:offset+length];offset+=length
    handle=kernel.LoadLibraryExW(str(exe.resolve()),None,2)
    if not handle:raise ctypes.WinError(ctypes.get_last_error())
    digest=hashlib.sha256();nonempty=overflow=0
    try:
        for bits in range(65536):
            kind=bits if bits<32768 else bits-65536
            requested=(kind+0x223)&0xffffffff
            buffer=ctypes.create_string_buffer(255)
            length=user.LoadStringA(handle,requested,buffer,255)
            actual=buffer.raw[:length]
            if buffer.raw[length]!=0 or actual!=expected.get(requested,b''):
                raise ValueError(f'LoadStringA mismatch for kind0x{bits:04X}, request0x{requested:08X}')
            digest.update(struct.pack('<IH',requested,length)+actual)
            nonempty+=bool(length)
            overflow+=len(actual.split(b'\0',1)[0])>=32
    finally:
        kernel.FreeLibrary(handle)
    return dict(exe_sha256=EXE_HASH,code_page=1252,kinds=65536,nonempty=nonempty,
        oversized_resource_results=overflow,lookup_stream_sha256=digest.hexdigest(),
        packed_sha256=metadata['sha256'],method='LoadLibraryExW AS_DATAFILE + LoadStringA capacity255')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True)
    args=parser.parse_args()
    print(json.dumps(verify(args.exe),indent=2))
