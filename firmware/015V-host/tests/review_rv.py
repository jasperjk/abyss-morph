"""Offline synthetic nine-argument calls to a generic 015V review ELF only."""
import sys
import ctypes as c
from pathlib import Path
import struct
from unicorn import Uc, UC_ARCH_RISCV, UC_MODE_RISCV32, UC_HOOK_CODE
from unicorn import riscv_const as r

if not __debug__:
    raise RuntimeError("Assertions required")
raw = Path(sys.argv[1]).read_bytes()
assert raw[:6] == b"\x7fELF\x01\x01"
entry, _, table, flags = struct.unpack_from("<4I", raw, 24)
count, strings = struct.unpack_from("<HH", raw, 48)
sections = [struct.unpack_from("<10I", raw, table+40*i) for i in range(count)]
names = raw[sections[strings][4]:]
section, = [s for s in sections if names[s[0]:].startswith(b".review\0")]
base, offset, size = section[3:6]
print(f"entry={entry:#x} offset={entry-base} bytes={size} flags={flags:#x}")
assert base in (65536,65538) and base <= entry < base+size and size <= 1366
assert flags & 6 == 4 and not any(s[1] in (4,9) and s[5] for s in sections)
fn = c.CDLL(str(Path(sys.argv[2]).resolve())).abyss_host
fn.argtypes = [c.c_void_p]*5+[c.c_uint32,c.c_void_p,c.c_uint32,c.c_void_p]
fn.restype = None
u = Uc(UC_ARCH_RISCV, UC_MODE_RISCV32)
u.mem_map(65536,4096,5)
u.mem_write(base,raw[offset:offset+size])
u.mem_map(0x20000,65536,3)
state,left,right,a,b,p,mode,sp = [0x21000+i*4096 for i in range(8)]
u.reg_write(r.UC_RISCV_REG_MSTATUS,0x6000)
def tick(cpu, pc, length, data):
    global steps, low
    steps += 1
    low = min(low,cpu.reg_read(r.UC_RISCV_REG_SP))
u.hook_add(UC_HOOK_CODE,tick)
guard = b"\xa5"*16
for stereo in (0,1):
    peak = 0
    low = sp
    host = c.create_string_buffer(struct.pack("<f",48000),56)
    u.mem_write(state-16,guard+bytes(host)+guard)
    for j in range(16):
        if j == 8:
            u.mem_write(state+4,bytes(4))
            c.memset(c.addressof(host)+4,0,4)
        x,y = [(c.c_float*64)(*[(i*k%64-32)/64 for i in range(64)]) for k in (1,7)]
        param = c.c_float([0,1,.35,float("nan")][j%4])
        inplace = j%2
        dest = left if inplace else a
        other = right if inplace else b
        for addr,obj in [(left,x),(right,y),(p,param),(mode,b"\xff"),(sp,struct.pack("<I",mode)),(b,bytes(256))]:
            u.mem_write(addr,bytes(obj))
        for i,val in enumerate([state,left,right,dest,other,64,p,stereo]):
            u.reg_write(r.UC_RISCV_REG_A0+i,val)
        u.reg_write(r.UC_RISCV_REG_SP,sp)
        u.reg_write(r.UC_RISCV_REG_RA,base+4092)
        steps = 0
        u.emu_start(entry,base+4092,count=200000)
        assert u.reg_read(r.UC_RISCV_REG_PC)==base+4092 and u.reg_read(r.UC_RISCV_REG_SP)==sp
        peak = max(peak,steps)
        out = x if inplace else (c.c_float*64)()
        out_r = y if inplace else (c.c_float*64)()
        result = c.c_uint8(255)
        fn(host,x,y,out,out_r,64,c.byref(param),stereo,c.byref(result))
        assert u.mem_read(mode,1)==bytes([stereo]) and result.value==stereo
        assert u.mem_read(dest,256)==bytes(out) and u.mem_read(other,256)==bytes(out_r)
        assert u.mem_read(state-16,88)==guard+bytes(host)+guard
    print(f"PASS stereo={stereo} blocks=16 peak_instructions={peak} max_stack_delta={sp-low}")
