"""Run jr_start407 once on ARM with Garmin 4.07 SRAM addresses and a 4096+-byte heap.

This entry replaces the synthetic 0x500000 virtual_services layout: loader
tables, client/link/front state and the 16-byte aligned heap live in the
4.07 SRAM window at 0x20000000, and the stock 4.07 firmware is loaded at
0x80100000 for the stock scheduler/mutex callbacks. The complete startup path
is recorded through jr_front_open and its first claim exchange.
"""
import ctypes as C, json, os, struct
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
assert (HEAP & 15) == 0 and HEAP_SIZE >= 4096 and HEAP + HEAP_SIZE <= STACK
CFG = bytes([9, 2, 39, 0, 1, 1, 0, 128, 50, 9, 4, 0, 0, 3, 255,
             0, 0, 0, 7, 5, 2, 2, 64, 0, 0, 7, 5, 129, 2, 64, 0, 0,
             7, 5, 131, 3, 8, 0, 10])
MILESTONES = ['jr_start407', 'j407_ready', 'j407_register_profile',
              'j407_scope_install', 'j407_scope_current', 'rhb_prepare_runtime',
              'jr_front_open', 'jarmin_usb_open', 'jr_packet_exchange']

def pack(*words):
    return struct.pack('<' + 'I' * len(words), *words)

def ordered(trace, seq):
    pos = -1
    for item in seq:
        found = False
        for i in range(pos + 1, len(trace)):
            if trace[i] == item:
                pos = i
                found = True
                break
        assert found, (item, trace)

def run_startup(release='50.00.07'):
    u = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
    u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_A8)
    with open('receiver-407-usb.LAB.elf', 'rb') as f:
        elf = ELFFile(f)
        for seg in elf.iter_segments():
            if seg['p_type'] == 'PT_LOAD':
                a = seg['p_vaddr']
                base = a & ~4095
                u.mem_map(base, (a - base + seg['p_memsz'] + 4095) & ~4095)
                u.mem_write(a, seg.data())
        symbols = {s.name: s['st_value'] for s in
                   elf.get_section_by_name('.symtab').iter_symbols() if s.name}

    # Garmin 4.07 SRAM window, plus the 4.07 pages used by the stock provider.
    u.mem_map(SRAM, SRAM_SIZE)
    for page in (0x81b88000, 0x81b89000, 0x81b8b000, 0x81120000,
                 0x81ba1000, 0x25005000):
        u.mem_map(page, 4096)

    class Layout:
        pass

    layout = Layout()
    layout.profile = PROFILE
    layout.boot = BOOT
    layout.tables = [RUNTIME_TABLE, PLATFORM_TABLE, IO_TABLE]
    layout.heap = HEAP
    layout.deny = None

    # Real Thumb stubs at real 4.07 addresses. The admit/entropy/link hooks
    # below replace their behaviour at those addresses.
    u.mem_write(RET1_STUB, bytes([0x01, 0x20, 0x70, 0x47]))
    for stub in (ADMIT_STUB, ENTROPY_STUB, SEND_STUB, RECV_STUB):
        u.mem_write(stub, bytes([0x70, 0x47]))

    trace = []
    sent = bytearray()

    def admit(u, pc, size, user):
        u.reg_write(UC_ARM_REG_R0, 0 if layout.deny == 'admit' else 1)
        u.reg_write(UC_ARM_REG_PC, u.reg_read(UC_ARM_REG_LR))

    def entropy(u, pc, size, user):
        p = u.reg_read(UC_ARM_REG_R1)
        n = u.reg_read(UC_ARM_REG_R2)
        if p and 0 < n <= 256:
            u.mem_write(p, bytes((i * 37 + 11) & 255 for i in range(n)))
        u.reg_write(UC_ARM_REG_R0, 1)
        u.reg_write(UC_ARM_REG_PC, u.reg_read(UC_ARM_REG_LR))

    def link_send(u, pc, size, user):
        ptr = u.reg_read(UC_ARM_REG_R1)
        n = u.reg_read(UC_ARM_REG_R2)
        sent[:] = bytes(u.mem_read(ptr, n))
        assert len(sent) >= 12 and sent[8] == 0 and sent[9] == 0
        assert ((sent[10] << 8) | sent[11]) == len(sent) - 12
        trace.append('link.send')
        u.reg_write(UC_ARM_REG_R0, 0)
        u.reg_write(UC_ARM_REG_PC, u.reg_read(UC_ARM_REG_LR))

    def link_receive(u, pc, size, user):
        ptr = u.reg_read(UC_ARM_REG_R1)
        cap = u.reg_read(UC_ARM_REG_R2)
        used = u.reg_read(UC_ARM_REG_R3)
        assert sent and cap >= 12 + (len(sent) - 12)
        q = bytes(sent[12:])
        assert q[:4] == b'JIO1' and q[4] == 1 and len(q) == 20
        reply = q[:12] + bytes(8)
        part = (bytes(sent[:4]) + bytes(sent[4:8]) +
                bytes([1, 0, (len(reply) >> 8) & 255, len(reply) & 255]) + reply)
        u.mem_write(ptr, part)
        u.mem_write(used, pack(len(part)))
        trace.append('link.receive')
        u.reg_write(UC_ARM_REG_R0, 0)
        u.reg_write(UC_ARM_REG_PC, u.reg_read(UC_ARM_REG_LR))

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
        try:
            u.emu_start(addr, STOP, count=300000)
        except Exception:
            print('stop', hex(u.reg_read(UC_ARM_REG_PC)), trace[-10:])
            raise
        assert u.reg_read(UC_ARM_REG_PC) == STOP
        assert u.reg_read(UC_ARM_REG_SP) == STACK
        return C.c_int32(u.reg_read(regs[0])).value

    for name in MILESTONES:
        assert name in symbols, name
        a = symbols[name] & ~1
        u.hook_add(UC_HOOK_CODE,
                   lambda cpu, pc, size, user, n=name: trace.append(n),
                   begin=a, end=a)

    stock = stock407.install(u, layout, symbols, call, pack)
    startup = call('jr_start407', PROFILE, BOOT, CLIENT, FRONT)
    assert startup == 0, startup

    ordered(trace, ['jr_start407', 'j407_ready', 'j407_register_profile',
                    'j407_ready', 'j407_scope_install', 'j407_scope_current',
                    'rhb_prepare_runtime', 'jr_front_open', 'jarmin_usb_open',
                    'jr_packet_exchange', 'link.send', 'link.receive'])
    assert 'jr_front_open' in trace

    report = dict(release=release, entry='jr_start407', result=startup,
                  jr_front_open=0, generation=GEN,
                  heap=hex(HEAP), heap_size=HEAP_SIZE, physical=False,
                  addresses=dict(sram=hex(SRAM), stack=hex(STACK),
                                 profile=hex(PROFILE), boot=hex(BOOT),
                                 runtime=hex(RUNTIME), tasks=hex(TASKS),
                                 allocator=hex(ALLOCATOR),
                                 tables=[hex(x) for x in layout.tables],
                                 client=hex(CLIENT), link=hex(LINK),
                                 front=hex(FRONT), config=hex(CONFIG_DESC)),
                  stock_sha256=stock.get('sha256'), trace=trace)
    return report

if __name__ == '__main__':
    report = run_startup(os.getenv('JR_CPU0', '50.00.07'))
    Path('start407-real.json').write_text(json.dumps(report, indent=2))
    print('PASS jr_start407 real 4.07 SRAM startup with 4096+-byte heap through jr_front_open')
