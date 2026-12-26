from run_bulk import BUF
from run_consumer import MMIO,ACTIVE,STATE,SLOT,BEGIN
def transfer(v,delta,req,payload,config=0x8083):
    pipe=v.rd(req+24,2)
    cap=v.rd(req+16,4)
    ptr=v.rd(req+8,4)
    assert pipe in (6,7) and cap in (4,8) and len(payload)<=cap
    v.allow_lower=True
    v.w(MMIO+108,2,cap)
    v.w(0x38099d34+12*pipe,2,pipe)
    v.w(0x38099d34+12*pipe+10,2,0)
    v.w(MMIO+104,2,config)
    v.w(MMIO+0xd0+2*pipe,2,0xc0)
    v.w(MMIO+108,2,0x1000|cap)
    v.w(MMIO+8,2,1)
    v.w(MMIO+94,2,0x1000)
    v.w(MMIO+0xd2,2,0xc0)
    v.w(STATE+2*pipe,2,0)
    v.pc=BEGIN+delta
    v.r[11:14]=[2,SLOT,0x198e065e+delta]
    v.r[9]=17;v.r[15]-=12
    for _ in range(500):
        if v.pc==0x198df6d8+delta:break
        v.step()
    else:raise RuntimeError(hex(v.pc))
    assert v.r[4:7]==[pipe,cap,ptr] and v.rd(ACTIVE+4*pipe,4)==req
    assert v.rd(STATE+2*pipe,2)==1 and len(v.arrival)==1
    v.invoke(0x198df6d8+delta,pipe,cap,ptr)
    assert v.r[0]==0 and v.rd(0x38099b14+pipe*4,4)==cap
    v.w(MMIO+34,2,0x2000|len(payload))
    v.fifo_in=bytearray(payload+b'\xa5'*((-len(payload))%4))
    v.invoke(0x198dfa64+delta,pipe)
    assert v.rd(0x38099b64+4*pipe,4)==len(payload),(v.r[0],v.mmio)
    assert v.rd(0x38099b14+4*pipe,4)==cap-len(payload)
    assert bytes(v.rd(ptr+i,1) for i in range(len(payload)))==payload
    v.invoke(0x198dfbba+delta,pipe,2 if len(payload)<cap else 0)
    assert v.rd(req+16,4)==len(payload)

