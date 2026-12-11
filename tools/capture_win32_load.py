"""Capture original Win95 load/RNG stages and optional native dispatch steps.

Windows x64 Python only. Starts and owns one target process, restores each
breakpoint instruction before resuming, and terminates at completion/timeout.
No simulation outputs or heap values are supplied by this debugger.
"""

import argparse
import ctypes as C
from ctypes import wintypes as W
import hashlib
import json
import math
from pathlib import Path
import struct
import time

from probe_win32_dispatch import HASH
from probe_win32_misc import fields


class Startup(C.Structure):
    _fields_ = [('cb', W.DWORD), ('reserved', W.LPWSTR), ('desktop', W.LPWSTR),
                ('title', W.LPWSTR), ('x', W.DWORD), ('y', W.DWORD),
                ('width', W.DWORD), ('height', W.DWORD), ('chars_x', W.DWORD),
                ('chars_y', W.DWORD), ('fill', W.DWORD), ('flags', W.DWORD),
                ('show', W.WORD), ('reserved_size', W.WORD), ('reserved2', C.c_void_p),
                ('stdin', W.HANDLE), ('stdout', W.HANDLE), ('stderr', W.HANDLE)]


class Process(C.Structure):
    _fields_ = [('process', W.HANDLE), ('thread', W.HANDLE),
                ('pid', W.DWORD), ('tid', W.DWORD)]


class Event(C.Structure):
    _fields_ = [('code', W.DWORD), ('pid', W.DWORD), ('tid', W.DWORD),
                ('padding', W.DWORD), ('data', C.c_ubyte * 160)]


STAGES = {
    0x425828: 'allocated',
    0x4289f6: 'misc-assigned',
    0x4292ba: 'chunks-loaded',
    0x429351: 'utilities-complete',
    0x42798c: 'scratch-complete',
    0x427991: 'recount-complete',
    0x427998: 'graphs-complete',
    0x427369: 'wrapper-availability-complete',
    0x426b3c: 'demo-open-loaded',
}
RNG_POINTS = {
    0x47f50d: 'crt-tls-first-return',
    0x479d0e: 'crt-first-explicit-seed',
    0x4699cb: 'newspaper-tick-result',
    0x41ec39: 'feedback-tick-result',
    0x41ec49: 'game-tick-result',
    0x41ec51: 'game-feedback-seeded',
}
DISPATCH_ENTRY, DISPATCH_RETURN = 0x40eb0f, 0x40f0bd
INPUT_POINTS = {0x427284: 'city-file-open'}
PLANES = {
    'ALTM': (0x4b3a10, 32768), 'XTER': (0x4b2b58, 16384),
    'XBLD': (0x4b50f0, 16384), 'XZON': (0x4b2df0, 16384),
    'XUND': (0x4b3dd0, 16384), 'XTXT': (0x4b3200, 16384),
    'XBIT': (0x4b3710, 16384), 'XTRF': (0x4b3540, 4096),
    'XPLT': (0x4b3428, 4096), 'XVAL': (0x4b3ca8, 4096),
    'XCRM': (0x4b30d8, 4096), 'XPLC': (0x4b2030, 1024),
    'XFIR': (0x4b3678, 1024), 'XPOP': (0x4b3048, 1024),
    'XROG': (0x4b3c28, 1024), 'scratch': (0x4b52f8, 32768),
    'XGRP': (0x4b5070, 3328), 'building-counts': (0x4b30c8, 512),
    'sector-totals': (0x4b3530, 12), 'accounts': (0x4b50cc, 1792),
    'XLAB': (0x4b2d98, 6400), 'XMIC': (0x4b3fec, 1200),
    'XTHG': (0x4b3034, 480),
    'graph-maxima': (0x4b52f0, 64),
    'scan-totals': (0x4b3028, 32),
}


def capture(exe, out, timeout, dispatch_steps=0, expected_city=None):
    if not isinstance(dispatch_steps, int) or not 0 <= dispatch_steps <= 400:
        raise ValueError('dispatch step count must be 0..400')
    if not math.isfinite(timeout) or timeout <= 0:
        raise ValueError('timeout must be finite and positive')
    private_root = Path(__file__).resolve().parents[1] / 'work' / 'm1'
    if not out.resolve().is_relative_to(private_root.resolve()):
        raise ValueError('runtime captures must remain under ignored work/m1')
    if C.sizeof(C.c_void_p) != 8:
        raise RuntimeError('requires Windows x64 Python')
    if hashlib.sha256(exe.read_bytes()).hexdigest() != HASH:
        raise ValueError('unexpected original executable SHA-256')
    city = expected_city if expected_city is not None else exe.parent / 'DEMOCITY.SC2'
    expected_city_hash = hashlib.sha256(city.read_bytes()).hexdigest()
    city_hash = None
    out.mkdir(parents=True, exist_ok=True)
    kernel = C.WinDLL('kernel32', use_last_error=True)
    signatures = {
        'CreateProcessW': ([W.LPCWSTR, W.LPWSTR, C.c_void_p, C.c_void_p, W.BOOL,
                            W.DWORD, C.c_void_p, W.LPCWSTR, C.POINTER(Startup), C.POINTER(Process)], W.BOOL),
        'ReadProcessMemory': ([W.HANDLE, C.c_void_p, C.c_void_p, C.c_size_t, C.POINTER(C.c_size_t)], W.BOOL),
        'WriteProcessMemory': ([W.HANDLE, C.c_void_p, C.c_void_p, C.c_size_t, C.POINTER(C.c_size_t)], W.BOOL),
        'WaitForDebugEvent': ([C.POINTER(Event), W.DWORD], W.BOOL),
        'ContinueDebugEvent': ([W.DWORD, W.DWORD, W.DWORD], W.BOOL),
        'Wow64GetThreadContext': ([W.HANDLE, C.c_void_p], W.BOOL),
        'Wow64SetThreadContext': ([W.HANDLE, C.c_void_p], W.BOOL),
        'OpenThread': ([W.DWORD, W.BOOL, W.DWORD], W.HANDLE),
        'FlushInstructionCache': ([W.HANDLE, C.c_void_p, C.c_size_t], W.BOOL),
        'TerminateProcess': ([W.HANDLE, W.UINT], W.BOOL),
        'WaitForSingleObject': ([W.HANDLE, W.DWORD], W.DWORD),
        'SuspendThread': ([W.HANDLE], W.DWORD),
        'ResumeThread': ([W.HANDLE], W.DWORD),
        'CloseHandle': ([W.HANDLE], W.BOOL),
    }
    for name, (args, result) in signatures.items():
        function = getattr(kernel, name)
        function.argtypes, function.restype = args, result

    def check(result):
        if not result:
            raise C.WinError(C.get_last_error())
        return result

    process = Process()
    startup = Startup(cb=C.sizeof(Startup), flags=1, show=1)
    command = C.create_unicode_buffer(f'"{exe}"')
    check(kernel.CreateProcessW(str(exe), command, None, None, False, 2, None,
                                str(exe.parent), C.byref(startup), C.byref(process)))
    threads = {process.tid: process.thread}
    originals, snapshots, events = {}, [], []
    rng_observations, tls_by_thread = [], {}
    dispatch_records = []
    input_observations = []
    delta = 0

    def read(address, size):
        buffer = C.create_string_buffer(size)
        done = C.c_size_t()
        check(kernel.ReadProcessMemory(process.process, address, buffer, size, C.byref(done)))
        if done.value != size:
            raise RuntimeError('partial process read')
        return buffer.raw

    def write(address, data):
        done = C.c_size_t()
        check(kernel.WriteProcessMemory(process.process, address, data, len(data), C.byref(done)))
        if done.value != len(data):
            raise RuntimeError('partial breakpoint write')
        check(kernel.FlushInstructionCache(process.process, address, len(data)))

    def arm(preferred):
        address = preferred + delta
        if address in originals:
            raise RuntimeError('breakpoint already armed')
        originals[address] = read(address, 1)
        write(address, b'\xcc')

    def snapshot(address, tid, label=None):
        is_dispatch = label is not None
        label = label if is_dispatch else STAGES[address - delta]
        directory = out / label
        directory.mkdir(exist_ok=True)
        records = {}
        # Native global region includes MISC destinations, row-pointer tables,
        # scratch indices, utility counters, and game/feedback RNG globals.
        blocks = {'globals': (0x4b0000 + delta, 0x8000)}
        if tid in tls_by_thread:
            blocks['crt-tls'] = (tls_by_thread[tid], 112)
        for name, (slot, size) in PLANES.items():
            pointer = int.from_bytes(read(slot + delta, 4), 'little')
            if pointer:
                blocks[name] = (pointer, size)
        if not is_dispatch and label != 'allocated':
            for field in fields():
                pointer = (int.from_bytes(read(field.destination + delta, 4), 'little')
                           if field.indirect else field.destination + delta)
                extent = max(offset for _, offset in field.elements()) + field.bits // 8
                blocks['misc-' + field.name] = (pointer, extent)
        for name, (pointer, size) in blocks.items():
            payload = read(pointer, size)
            (directory / (name + '.bin')).write_bytes(payload)
            records[name] = {'address': f'{pointer:08X}', 'size': size,
                             'sha256': hashlib.sha256(payload).hexdigest(),
                             'nonzero_bytes': sum(value != 0 for value in payload)}
        record = {'stage': label, 'site': f'{address - delta:08X}',
                  'runtime_site': f'{address:08X}', 'thread': tid, 'blocks': records}
        # Separate read-only WOW64_CONTEXT_FLOATING_POINT request. Never pass
        # this buffer to SetThreadContext: breakpoint writeback remains FULL
        # (control/integer/segments), without floating-point flags or values.
        # SDK winnt.h: FloatSave follows flags and six debug DWORDs; ControlWord
        # is its first DWORD (offset28), StatusWord is next (offset32).
        floating = C.create_string_buffer(716)
        struct.pack_into('<I', floating, 0, 0x10008)
        check(kernel.Wow64GetThreadContext(threads[tid], floating))
        record['x87_control_word'] = f'{struct.unpack_from("<I", floating, 28)[0] & 0xffff:04X}'
        record['x87_status_word'] = f'{struct.unpack_from("<I", floating, 32)[0] & 0xffff:04X}'
        record['fdiv_compatibility_flag'] = int.from_bytes(read(0x4d3b9c + delta, 4), 'little')
        if is_dispatch:
            record['steps'] = int.from_bytes(read(0x4b3a04 + delta, 4), 'little', signed=True)
            for name, slot in (('month', 0x4b3c1c), ('season', 0x4b3fe8), ('elapsed_years', 0x4b3c20)):
                record[name] = int.from_bytes(read(slot + delta, 2), 'little', signed=True)
            dispatch_records.append(record)
            print(f'Captured {label}: steps={record["steps"]}', flush=True)
        else:
            snapshots.append(record)
            print(f'Captured {label}: scratch nonzero={records.get("scratch", {}).get("nonzero_bytes")}', flush=True)

    deadline = time.monotonic() + timeout
    failure = None
    timeout_contexts = []
    pending_event = None
    try:
        (out / 'owned-process.json').write_text(json.dumps({'pid': process.pid, 'tid': process.tid}))
        while time.monotonic() < deadline:
            event = Event()
            if not kernel.WaitForDebugEvent(C.byref(event), 200):
                if C.get_last_error() == 121:
                    continue
                raise C.WinError(C.get_last_error())
            data = bytes(event.data)
            pending_event = (event.pid, event.tid)
            status = 0x10002  # DBG_CONTINUE
            if event.code == 3:  # CREATE_PROCESS_DEBUG_EVENT
                base = struct.unpack_from('<Q', data, 24)[0]
                if read(base, 2) != b'MZ':
                    raise RuntimeError('debug event image base is not an executable')
                delta = base - 0x400000
                for preferred in (*STAGES, *RNG_POINTS, *INPUT_POINTS):
                    arm(preferred)
                file_handle = struct.unpack_from('<Q', data)[0]
                if file_handle:
                    kernel.CloseHandle(file_handle)
            elif event.code == 2:  # CREATE_THREAD_DEBUG_EVENT
                threads[event.tid] = struct.unpack_from('<Q', data)[0]
            elif event.code == 6:  # LOAD_DLL_DEBUG_EVENT
                file_handle = struct.unpack_from('<Q', data)[0]
                if file_handle:
                    kernel.CloseHandle(file_handle)
            elif event.code == 1:  # EXCEPTION_DEBUG_EVENT
                code = struct.unpack_from('<I', data)[0]
                address = struct.unpack_from('<Q', data, 16)[0]
                if code in (0x80000003, 0x4000001f) and address in originals:
                    thread = threads[event.tid]
                    context = C.create_string_buffer(716)
                    struct.pack_into('<I', context, 0, 0x10007)
                    check(kernel.Wow64GetThreadContext(thread, context))
                    preferred = address - delta
                    if preferred in STAGES:
                        snapshot(address, event.tid)
                        if preferred == 0x426b3c and dispatch_steps:
                            arm(DISPATCH_ENTRY)
                    elif preferred == DISPATCH_ENTRY:
                        if len(dispatch_records) % 2:
                            raise RuntimeError('nested/unpaired dispatcher entry')
                        snapshot(address, event.tid, f'dispatch-{len(dispatch_records) // 2 + 1:04d}-before')
                        arm(DISPATCH_RETURN)
                    elif preferred == DISPATCH_RETURN:
                        if not len(dispatch_records) % 2 or dispatch_records[-1]['thread'] != event.tid:
                            raise RuntimeError('unpaired dispatcher return')
                        snapshot(address, event.tid, f'dispatch-{len(dispatch_records) // 2 + 1:04d}-after')
                        if len(dispatch_records) // 2 < dispatch_steps:
                            arm(DISPATCH_ENTRY)
                    elif preferred in INPUT_POINTS:
                        esp = struct.unpack_from('<I', context, 196)[0]
                        pointer = int.from_bytes(read(esp + 4, 4), 'little')
                        raw = bytearray()
                        for offset in range(260):
                            byte = read(pointer + offset, 1)
                            if byte == b'\0':
                                break
                            raw.extend(byte)
                        else:
                            raise RuntimeError('native city filename exceeds MAX_PATH bound')
                        native_path = Path(raw.decode('mbcs'))
                        if not native_path.is_absolute():
                            native_path = exe.parent / native_path
                        native_path = native_path.resolve()
                        city_hash = hashlib.sha256(native_path.read_bytes()).hexdigest()
                        input_observations.append({'kind': INPUT_POINTS[preferred], 'site': f'{preferred:08X}',
                                                   'path': str(native_path), 'sha256': city_hash, 'thread': event.tid})
                        if city_hash != expected_city_hash:
                            raise RuntimeError('native city input differs from expected reference; stage CITIES profile before capture')
                    else:
                        eax = struct.unpack_from('<I', context, 176)[0]
                        observation = {'kind': RNG_POINTS[preferred], 'site': f'{preferred:08X}',
                                       'thread': event.tid, 'eax': eax}
                        if preferred == 0x47f50d:
                            tls_by_thread[event.tid] = eax
                            observation['state'] = int.from_bytes(read(eax + 20, 4), 'little')
                            observation['tls_address'] = f'{eax:08X}'
                        if preferred == 0x479d0e:
                            observation['seed'] = struct.unpack_from('<I', context, 172)[0]
                            esp = struct.unpack_from('<I', context, 196)[0]
                            observation['caller_return'] = f'{int.from_bytes(read(esp, 4), "little") - delta:08X}'
                        if preferred == 0x41ec51:
                            observation['game'] = int.from_bytes(read(0x4b6780 + delta, 4), 'little')
                            observation['feedback'] = int.from_bytes(read(0x4b677c + delta, 4), 'little')
                        rng_observations.append(observation)
                    write(address, originals.pop(address))
                    struct.pack_into('<I', context, 184, address)
                    check(kernel.Wow64SetThreadContext(thread, context))
                elif code not in (0x80000003, 0x4000001f):
                    events.append({'exception': f'{code:08X}', 'address': f'{address:08X}'})
                    status = 0x80010001  # DBG_EXCEPTION_NOT_HANDLED
            elif event.code == 5:
                failure = 'target exited before all stages'
                break
            check(kernel.ContinueDebugEvent(event.pid, event.tid, status))
            pending_event = None
            if not originals:
                break
        if (len(snapshots) != len(STAGES) or originals or len(dispatch_records) != dispatch_steps * 2) and failure is None:
            failure = 'bounded observation timeout; missing stages retained'
            (out / 'timeout-globals.bin').write_bytes(read(0x4b0000 + delta, 0x8000))
            for tid, thread in threads.items():
                if kernel.SuspendThread(thread) != 0xffffffff:
                    try:
                        context = C.create_string_buffer(716)
                        struct.pack_into('<I', context, 0, 0x10007)
                        if kernel.Wow64GetThreadContext(thread, context):
                            esp = struct.unpack_from('<I', context, 196)[0]
                            stack_size = min(512, 0x1000 - (esp & 0xfff)) & ~3
                            stack = read(esp, stack_size)
                            candidates = [value - delta for value in struct.unpack(f'<{stack_size // 4}I', stack)
                                          if 0x400000 + delta <= value < 0x535000 + delta]
                            timeout_contexts.append({'thread': tid, 'eip': f'{struct.unpack_from("<I", context, 184)[0]:08X}',
                                                     'esp': f'{esp:08X}', 'image_stack_candidates': [f'{value:08X}' for value in candidates]})
                    finally:
                        kernel.ResumeThread(thread)
    except BaseException as error:
        failure = f'{type(error).__name__}: {error}'
        raise
    finally:
        kernel.TerminateProcess(process.process, 0)
        # A debuggee cannot finish teardown while its exit debug event is held.
        # Drain/continue only this owned process's events during bounded cleanup.
        if pending_event is not None:
            kernel.ContinueDebugEvent(*pending_event, 0x10002)
        cleanup_deadline = time.monotonic() + 5
        while kernel.WaitForSingleObject(process.process, 0) == 258 and time.monotonic() < cleanup_deadline:
            event = Event()
            if kernel.WaitForDebugEvent(C.byref(event), 100):
                if event.code in (3, 6):
                    handle = struct.unpack_from('<Q', bytes(event.data))[0]
                    if handle:
                        kernel.CloseHandle(handle)
                kernel.ContinueDebugEvent(event.pid, event.tid, 0x10002)
        if kernel.WaitForSingleObject(process.process, 0) != 0:
            failure = (failure + '; ' if failure else '') + 'owned process termination did not complete within 5 seconds'
        for handle in set(threads.values()):
            kernel.CloseHandle(handle)
        kernel.CloseHandle(process.process)
        manifest = {'binary_sha256': HASH, 'city_sha256': city_hash,
                    'expected_city_sha256': expected_city_hash,
                    'input_observations': input_observations,
                    'scope': 'actual original process; load/RNG and paired dispatcher entry/return breakpoints; no supplied simulation outputs',
                    'timeout_seconds': timeout, 'failure': failure, 'events': events,
                    'runtime_image_base': f'{0x400000 + delta:08X}',
                    'rng_observations': rng_observations,
                    'dispatch_requested_steps': dispatch_steps,
                    'dispatch_records': dispatch_records,
                    'missing_rng_observations': [RNG_POINTS[site - delta] for site in originals if site - delta in RNG_POINTS],
                    'missing_input_observations': [INPUT_POINTS[site - delta] for site in originals if site - delta in INPUT_POINTS],
                    'timeout_contexts': timeout_contexts,
                    'missing_stages': [stage for stage in STAGES.values()
                                       if stage not in {record['stage'] for record in snapshots}],
                    'snapshots': snapshots}
        (out / 'runtime-load.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    if failure:
        raise RuntimeError(failure)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--timeout', type=float, default=45)
    parser.add_argument('--dispatch-steps', type=int, default=0)
    parser.add_argument('--expected-city', '--city', dest='expected_city', type=Path,
                        help='expected input identity; stage original CITIES profile separately; native filename/hash is checked')
    args = parser.parse_args()
    capture(args.exe.resolve(), args.out, args.timeout, args.dispatch_steps,
            args.expected_city.resolve() if args.expected_city else None)
