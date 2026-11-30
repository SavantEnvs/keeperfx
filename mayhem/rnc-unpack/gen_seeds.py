# Writes RNC method-1 files (valid header + packed/unpacked CRC16) for the rnc-unpack target and the test.sh
# known-answer check: python3 gen_seeds.py <dir>  (also writes <dir>.expect/<name> = unpacked bytes if that dir exists).
# The kat/*.out files are those unpacked bytes, renamed .rnc -> .out.
import struct, sys, os
def crc(data):
    tab=[]
    for i in range(256):
        v=i
        for _ in range(8): v=(v>>1)^0xA001 if v&1 else v>>1
        tab.append(v)
    v=0
    for b in data: v^=b; v=(v>>8)^tab[v&0xff]
    return v
class W:
    # bit stream of 16-bit LE words, LSB first; literal bytes interleaved as rnc_unpack expects
    def __init__(s): s.out=bytearray(); s.cur=0; s.n=0; s.curpos=None
    def bits(s,val,n):
        for i in range(n):
            if s.n==0:
                s.curpos=len(s.out); s.out+=b'\0\0'; s.cur=0
            s.cur|=((val>>i)&1)<<s.n; s.n+=1
            struct.pack_into('<H',s.out,s.curpos,s.cur)
            if s.n==16: s.n=0
    def lits(s,data): s.out+=data
    def done(s): s.out+=b'\0\0\0\0'; return bytes(s.out)
def mirror(x,n):
    r=0
    for i in range(n):
        if x>>i&1: r|=1<<(n-1-i)
    return r
def table(w,lens):
    w.bits(len(lens),5)
    for l in lens: w.bits(l,4)
    codes={}; codeb=0
    for L in range(1,max(lens+[1])+1):
        for j,l in enumerate(lens):
            if l==L: codes[j]=(mirror(codeb,L),L); codeb+=1
        codeb<<=1
    return codes
def value(w,codes,v):
    # encode v with the table: symbol s covers [2^(s-1), 2^s) for s>=2, s=v for v<2
    s = v if v<2 else v.bit_length()
    c,L=codes[s]; w.bits(c,L)
    if s>=2: w.bits(v & ((1<<(s-1))-1), s-1)
LENS=[3,3,3,3,3,3,4,4,4,4]   # symbols 0..9 (values up to 511); Kraft sum exactly 1
def pack(chunks):
    """chunks: list of chunk lists of (literal_bytes, (dist,len) or None)"""
    w=W(); w.bits(0,2); out=bytearray()
    for ch in chunks:
        raw=table(w,LENS); dist=table(w,LENS); ln=table(w,LENS)
        w.bits(len(ch),16)
        for lit,match in ch:
            value(w,raw,len(lit))
            if lit: w.lits(lit); out+=lit
            if match:
                d,l=match; value(w,dist,d-1); value(w,ln,l-2)
                for _ in range(l): out.append(out[-d])
    packed=w.done()
    hdr=struct.pack('>IIIHHH',0x524e4301,len(out),len(packed),crc(out),crc(packed),0)
    return hdr+packed, bytes(out)
outdir=sys.argv[1]; os.makedirs(outdir,exist_ok=True)
cases={
 'lit_only.rnc':[[(b'Hello, KeeperFX tile set!',None)]],
 'lit_match.rnc':[[(b'abcd',(4,12)),(b'XYZ',None)]],
 'two_chunks.rnc':[[(b'dungeon',(7,7)),(b'',None)],[(b'imp',(1,9)),(b'!',None)]],
 'runs.rnc':[[(bytes(range(64)),(64,100)),(b'\x82'*3,(1,40)),(b'end',None)]],
 'long.rnc':[[(b'x'*300,(300,500)),(b'',None)]],
}
for name,ch in cases.items():
    p,o=pack(ch)
    open(os.path.join(outdir,name),'wb').write(p)
    open(os.path.join(outdir+'.expect',name),'wb').write(o) if os.path.isdir(outdir+'.expect') else None
