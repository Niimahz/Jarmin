"""Fault matrix for jr_start407 with exact return codes and trace stage.

Each case boots a fresh 4.07 ARM VM using the real-address layout, breaks one
startup stage (profile, boot, runtime/platform/io tables, heap or front), and
asserts the exact negative return code plus the last recorded trace stage.
No case may execute jr_front_open.
"""
import ctypes as C, json, struct
from pathlib import Path
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_HOOK_CODE
from unicorn.arm_const import (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2,
                               UC_ARM_REG_R3, UC_ARM_REG_SP, UC_ARM_REG_LR,
                               UC_ARM_REG_PC, UC_CPU_ARM_CORTEX_A8)
from elftools.elf.elffile import ELFFile
import stock407

SRAM = 0x20000000
SRAM_SIZE = 0x4000
STOP = 0x20000100
CLIENT = 0x20000200
LINK = 0x20000800
FRONT = 0x20000b00
CONFIG_DESC = 0x20000c00
PROFILE = 0x20001000
BOOT = 0x20001100
RUNTIME = BOOT + 64
TASKS = BOOT + 128
ALLOCATOR = BOOT + 160
RUNTIME_TABLE = 0x20001300
PLATFORM_TABLE = 0x20001400
IO_TABLE = 0x20001500
RET1_STUB = 0x20001700
ADMIT_STUB = 0x20001710
ENTROPY_STUB = 0x20001720
SEND_STUB = 0x20001800
RECV_STUB = 0x20001810
HEAP = 0x20002000
HEAP_SIZE = 0x1800
STACK = 0x20003f00
GEN = 7
CFG = bytes([9, 2, 39, 0, 1, 1, 0, 128, 50, 9, 4, 0, 0, 3, 255,
             0, 0, 0, 7, 5, 2, 2, 64, 0, 0, 7, 5, 129, 2, 64, 0, 0,
             7, 5, 131, 3, 8, 0, 10])

def pack(*words):
    return struct.pack('<' + 'I' * len(words), *words)

with open('receiver-407-usb.LAB.elf', 'rb') as f:
    elf = ELFFile(f)
    segments = []
    for seg in elf.iter_segments():
        if seg['p_type'] == 'PT_LOAD':
            segments.append((seg['p_vaddr'], seg.data(), seg['p_memsz']))
    symbols = {s.name: s['st_value'] for s in
               elf.get_section_by_name('.symtab').iter_symbols() if s.name}

milestones = ['jr_start407', 'j407_ready', 'j407_register_profile',
              'j407_scope_install', 'j407_scope_current', 'rhb_prepare_runtime',
              'jr_front_open', 'jarmin_usb_open', 'jr_packet_exchange']
for name in milestones:
    assert name in symbols, name

class Layout:
    pass

def build():
    u = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
    u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_A8)
    for a, data, memsz in segments:
        base = a & ~4095
        u.mem_map(base, (a - base + memsz + 4095) & ~4095)
        u.mem_write(a, data)
    u.mem_map(SRAM, SRAM_SIZE)
    for page in (0x81b88000, 0x81b89000, 0x81b8b000, 0x81120000,
                 0x81ba1000, 0x25005000):
        u.mem_map(page, 4096)

    layout = Layout()
    layout.profile = PROFILE
    layout.boot = BOOT
    layout.tables = [RUNTIME_TABLE, PLATFORM_TABLE, IO_TABLE]
    layout.heap = HEAP
    layout.deny = None

    u.mem_write(RET1_STUB, bytes([0x01, 0x20, 0x70, 0x47]))
    for stub in (ADMIT_STUB, ENTROPY_STUB, SEND_STUB, RECV_STUB):
        u.mem_write(stub, bytes([0x70, 0x47]))

    trace = []
    sent = bytearray()

    def admit(cpu, pc, size, user):
        cpu.reg_write(UC_ARM_REG_R0, 0 if layout.deny == 'admit' else 1)
        cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

    def entropy(cpu, pc, size, user):
        p = cpu.reg_read(UC_ARM_REG_R1)
        n = cpu.reg_read(UC_ARM_REG_R2)
        if p and 0 < n <= 256:
            cpu.mem_write(p, bytes((i * 37 + 11) & 255 for i in range(n)))
        cpu.reg_write(UC_ARM_REG_R0, 1)
        cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

    def link_send(cpu, pc, size, user):
        ptr = cpu.reg_read(UC_ARM_REG_R1)
        n = cpu.reg_read(UC_ARM_REG_R2)
        sent[:] = bytes(cpu.mem_read(ptr, n))
        assert len(sent) >= 12 and sent[8] == 0 and sent[9] == 0
        assert ((sent[10] << 8) | sent[11]) == len(sent) - 12
        trace.append('link.send')
        cpu.reg_write(UC_ARM_REG_R0, 0)
        cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

    def link_receive(cpu, pc, size, user):
        ptr = cpu.reg_read(UC_ARM_REG_R1)
        cap = cpu.reg_read(UC_ARM_REG_R2)
        used = cpu.reg_read(UC_ARM_REG_R3)
        assert sent and cap >= 12 + (len(sent) - 12)
        q = bytes(sent[12:])
        assert q[:4] == b'JIO1' and q[4] == 1 and len(q) == 20
        reply = q[:12] + bytes(8)
        part = (bytes(sent[:4]) + bytes(sent[4:8]) +
                bytes([1, 0, (len(reply) >> 8) & 255, len(reply) & 255]) + reply)
        cpu.mem_write(ptr, part)
        cpu.mem_write(used, pack(len(part)))
        trace.append('link.receive')
        cpu.reg_write(UC_ARM_REG_R0, 0)
        cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

    u.hook_add(UC_HOOK_CODE, admit, begin=ADMIT_STUB, end=ADMIT_STUB)
    u.hook_add(UC_HOOK_CODE, entropy, begin=ENTROPY_STUB, end=ENTROPY_STUB)
    u.hook_add(UC_HOOK_CODE, link_send, begin=SEND_STUB, end=SEND_STUB)
    u.hook_add(UC_HOOK_CODE, link_receive, begin=RECV_STUB, end=RECV_STUB)

    stub1 = RET1_STUB | 1
    u.mem_write(PROFILE, pack(
        ADMIT_STUB | 1, PROFILE, 1, 56, PROFILE, stub1, stub1, ENTROPY_STUB | 1,
        *([stub1] * 8), 1000, stub1, stub1))
    for addr, size in ((RUNTIME_TABLE, 40), (PLATFORM_TABLE, 60), (IO_TABLE, 44)):
        u.mem_write(addr, pack(1, size, *([stub1] * ((size - 8) // 4))))
    u.mem_write(RUNTIME, pack(1, 32, RUNTIME_TABLE, PLATFORM_TABLE, IO_TABLE,
                              HEAP, HEAP_SIZE, 0))
    u.mem_write(TASKS, pack(0, stub1, stub1, stub1, stub1))
    u.mem_write(ALLOCATOR, pack(0, stub1, stub1))
    u.mem_write(BOOT, pack(1, 20, RUNTIME, TASKS, ALLOCATOR))
    u.mem_write(CLIENT, bytes(1280))
    u.mem_write(LINK, pack(GEN, 0, 0, 0, SEND_STUB | 1, RECV_STUB | 1))
    u.mem_write(CONFIG_DESC, CFG)
    u.mem_write(FRONT, pack(LINK, CONFIG_DESC, len(CFG), GEN, 0))

    regs = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)

    def call(name, *args):
        addr = symbols[name]
        for reg, val in zip(regs, args):
            u.reg_write(reg, val)
        if len(args) > 4:
            u.mem_write(STACK, pack(*args[4:]))
        u.reg_write(UC_ARM_REG_SP, STACK)
        u.reg_write(UC_ARM_REG_LR, STOP | 1)
        u.emu_start(addr, STOP, count=300000)
        assert u.reg_read(UC_ARM_REG_PC) == STOP
        assert u.reg_read(UC_ARM_REG_SP) == STACK
        return C.c_int32(u.reg_read(regs[0])).value

    for name in milestones:
        a = symbols[name] & ~1
        u.hook_add(UC_HOOK_CODE,
                   lambda cpu, pc, size, user, n=name: trace.append(n),
                   begin=a, end=a)

    stock407.install(u, layout, symbols, call, pack)
    assert not trace
    return u, layout, call, trace

def w32(u, addr, value):
    u.mem_write(addr, pack(value))

def run_case(name, stage, fault, expected, mutate, expected_stage):
    u, layout, call, trace = build()
    mutate(u, layout)
    result = call('jr_start407', PROFILE, BOOT, CLIENT, FRONT)
    assert result == expected, (name, result, expected, trace)
    assert trace, (name, 'empty trace')
    assert trace[-1] == expected_stage, (name, trace[-1], expected_stage, trace)
    assert 'jr_front_open' not in trace, (name, trace)
    assert 'jarmin_usb_open' not in trace, (name, trace)
    assert 'link.send' not in trace, (name, trace)
    return dict(case=name, stage=stage, fault=fault, expected=expected,
                result=result, last_stage=trace[-1], trace=trace,
                jr_front_open=False)

cases = [
    ('front_link_missing', 'front', 'front->link=0', -10, 'jr_start407',
     lambda u, l: w32(u, FRONT, 0)),
    ('profile_tick_zero', 'profile', 'profile->tick_hz=0', -12, 'j407_ready',
     lambda u, l: w32(u, PROFILE + 64, 0)),
    ('profile_register_denied', 'profile', 'gate.admit=0 during register', -12,
     'j407_register_profile',
     lambda u, l: setattr(l, 'deny', 'admit')),
    ('boot_version_bad', 'boot', 'boot->version=0', -15, 'j407_ready',
     lambda u, l: w32(u, BOOT, 0)),
    ('runtime_table_gap', 'runtime_table', 'runtime slot 0 is zero', -15,
     'j407_ready', lambda u, l: w32(u, RUNTIME_TABLE + 8, 0)),
    ('platform_table_gap', 'platform_table', 'platform slot 0 is zero', -15,
     'j407_ready', lambda u, l: w32(u, PLATFORM_TABLE + 8, 0)),
    ('io_table_gap', 'io_table', 'io slot 0 is zero', -15, 'j407_ready',
     lambda u, l: w32(u, IO_TABLE + 8, 0)),
    ('heap_too_small', 'heap', 'heap_size=4095', -16, 'j407_ready',
     lambda u, l: w32(u, RUNTIME + 24, 4095)),
    ('heap_unaligned', 'heap', 'heap=base+8', -16, 'j407_ready',
     lambda u, l: w32(u, RUNTIME + 20, HEAP + 8)),
    ('front_config_mismatch', 'front', 'interface number changed to 1', -17,
     'j407_ready', lambda u, l: u.mem_write(CONFIG_DESC + 11, bytes([1]))),
    ('boot_task_current_missing', 'boot', 'tasks->current=0', -18,
     'j407_ready', lambda u, l: w32(u, BOOT + 144, 0)),
]

report = []
for name, stage, fault, expected, expected_stage, mutate in cases:
    report.append(run_case(name, stage, fault, expected, mutate,
                           expected_stage))

Path('start407-faults.json').write_text(
    json.dumps(dict(cases=report, physical=False), indent=2))
print('PASS', len(report),
      'jr_start407 fault stages with exact codes and trace, no jr_front_open')
