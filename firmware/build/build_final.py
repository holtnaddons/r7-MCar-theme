import struct,json,subprocess as sp,sys,os
sys.path.insert(0,'/home/claude/cgpt_stage7/reference')
from r7file import decode,encode
VER=int(os.environ['VER']); OUT=os.environ['OUT']
BASE_FULL='/home/claude/inttest/R7_STUI_RealTheme_v1011.bin'
SCO,SCL=0x28aa65,0x31000; UIO,UIL=24,195072; PBASE=0x08008000
VW=0x1C00|VER; FOOT=struct.pack('<H',VW)+b'\x44\x52'
name2addr={p[2]:int(p[0],16) for p in (l.split() for l in sp.check_output(['llvm-nm','shark_split.elf'],text=True).splitlines()) if len(p)==3}
def br(src,dst,link):
    o=dst-(src+4);s=(o>>24)&1;i1=(o>>23)&1;i2=(o>>22)&1;j1=(~i1^s)&1;j2=(~i2^s)&1
    return struct.pack('<HH',0xf000|s<<10|(o>>12)&0x3ff,(0xd000 if link else 0x9000)|j1<<13|j2<<11|(o>>1)&0x7ff)
t1=open('t1.bin','rb').read(); t2=open('t2.bin','rb').read()
ST=bytearray(open('/home/claude/stui.bin','rb').read())
ST[0x0802c1fc-PBASE:0x0802c1fc-PBASE+len(t1)]=t1
ST[0x08030d80-PBASE:0x08030d80-PBASE+len(t2)]=t2
# hooks: apply all manifest hooks EXCEPT my_state (v1011 leaves it stock/native); recompute branch to current symbol
HM=json.load(open('/home/claude/cgpt_stage7/output/hook_manifest.json')); nh=0; skipped=[]
for h in HM['hooks']:
    nm=h['name']
    if nm=='my_state': skipped.append(nm); continue      # native stock state -- NOT hooked
    if nm not in name2addr: skipped.append(nm+'(nosym)'); continue
    f=int(h['stui_site'],16)-0x08000000; src=PBASE+f
    if bytes(ST[f:f+len(bytes.fromhex(h['original']))])!=bytes.fromhex(h['original']): print('WARN orig',nm)
    ST[f:f+4]=br(src,name2addr[nm], 1 if h['kind']=='BL' else 0); nh+=1
print('hooks applied %d, skipped %s'%(nh,skipped))
# cuts
CM=json.load(open('/home/claude/cgpt_stage7/output/compact_cut_manifest.json')); nc=0
for p in CM['patches']:
    f=int(p['file_offset'],16); bef=bytes.fromhex(p['before']); aft=bytes.fromhex(p['after'])
    if bytes(ST[f:f+len(bef)])!=bef: print('WARN cut',hex(f))
    ST[f:f+len(aft)]=aft; nc+=1
# LCD: COMPUTE branch to theme symbol (B.W), not the manifest's stale fixed bytes
LM=json.load(open('/home/claude/cgpt_stage7/output/lcd_gate_manifest.json')); nl=0
for h in LM['hooks']:
    f=int(h['at'],16)-0x08000000; src=PBASE+f
    if bytes(ST[f:f+len(bytes.fromhex(h['expected']))])!=bytes.fromhex(h['expected']): print('WARN lcd',hex(f))
    ST[f:f+4]=br(src,name2addr[h['symbol']],0); nl+=1
print('cuts %d, lcd %d'%(nc,nl))
ST[0x400:0x402]=struct.pack('<H',VW)
full=bytearray(open(BASE_FULL,'rb').read())
full[SCO:SCO+SCL]=encode(182,bytes(ST))
full[0x2bba65:0x2bba65+4]=FOOT; full[0x2fa18:0x2fa18+4]=FOOT
dui=bytearray(decode(182,full[UIO:UIO+UIL])); dui[0x400:0x402]=struct.pack('<H',VW); full[UIO:UIO+UIL]=encode(182,bytes(dui))
open(OUT,'wb').write(full); print('WROTE',OUT,'version',VER)
