"""Finds functions reached only through pointers that the recompiler's list lacks: dwords in the data sections (and
immediates in code) which point into code, right after a ret/jmp/int3/nop, and are not known functions.
usage: missed.py [--add]  (--add writes them to [functions] in config/game.toml)"""
import struct, re, sys, capstone, bisect
d=open('assets/default.xbe','rb').read(); base=0x10000
nsec,secoff=struct.unpack_from('<II',d,0x11C); secs=[]
for i in range(nsec):
    fl,va,vs,ro,rs,na=struct.unpack_from('<IIIIII',d,secoff-base+i*0x38); secs.append((d[na-base:].split(b'\0')[0].decode(),va,vs,ro,rs))
code=[s for s in secs if s[0] in ('.text','DSOUND','D3D','D3DX','XGRPH','XPP','WMADEC') or s[0].startswith('BINK') and s[0]!='BINKDATA']
known=set(int(x,16) for x in re.findall(r'sub_([0-9A-F]{8})',open('generated/game/x86_func_mapping.cpp').read()))
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
def sec(v):
    for s in code:
        if s[1]<=v<s[1]+s[4]: return s
def off(v): s=sec(v); return s[3]+v-s[1]
found={}
def check(v,src):
    if v in known or v in found or not sec(v): return
    o=off(v); prev=d[o-1]
    ends=prev in (0xC3,0xCC,0x90) or d[o-3]==0xC2 or d[o-5]==0xE9 or d[o-2]==0xEB or d[o-6:o-4]==b'\xff\x25'
    if not ends: return
    n=0
    for ins in md.disasm(d[o:o+400],v):
        n+=1
        if ins.mnemonic in ('ret','jmp'): break
        if ins.mnemonic in ('int3','hlt','in','out','insb','outsb','arpl','les','lds','retf','into','aaa','aas','daa','das','salc'): return
        if n==40: break
    else: return
    found[v]=src
for s in secs:
    if s[0] in ('.rdata','.data','DOLBY') or s[0]=='BINKDATA':
        for i in range(0,min(s[2],s[4])-3,4): check(struct.unpack_from('<I',d,s[3]+i)[0],s[1]+i)
for s in code:
    b=d[s[3]:s[3]+s[4]]
    for i in range(1,len(b)-4):   # push imm32 / mov r,imm32 / mov [mem],imm32
        op=b[i-1]
        if op==0x68 or 0xB8<=op<=0xBF: check(struct.unpack_from('<I',b,i)[0],s[1]+i)
        elif i>=2 and b[i-2]==0xC7 or i>=3 and b[i-3]==0xC7 or i>=6 and b[i-6]==0xC7 or i>=4 and b[i-4]==0xC7: check(struct.unpack_from('<I',b,i)[0],s[1]+i)
for v in sorted(found):
    o=off(v); print('%06X from %06X  %s'%(v,found[v],'; '.join('%s %s'%(i.mnemonic,i.op_str) for i in list(md.disasm(d[o:o+24],v))[:4])))
print(len(found),'of',len(known))
if '--add' in sys.argv:
    t=open('config/game.toml').read(); new=''.join('0x%X = 0  # pointer at 0x%X\n'%(v,found[v]) for v in sorted(found))
    open('config/game.toml','w',newline='\n').write(t.replace('[functions]\n','[functions]\n'+new,1))
