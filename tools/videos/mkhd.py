import subprocess,re,sys,os
sys.path.insert(0,'@ROOT@/dol')
from gdis import S
BASE=0x81500000;TOP=0x817A8000
def build(out='hd.bin',extra=()):
    f='--target=powerpc-none-eabi -mcpu=750 -O2 -ffreestanding -fno-builtin -fno-pic -mno-altivec -Wall -Wno-unused-function'.split()
    for c in('hd.c','mpv.c'):subprocess.run(['clang',*f,*extra,'-c',c,'-o',c[:-2]+'_p.o'],check=True)
    subprocess.run(['clang','--target=powerpc-none-eabi','-c','head.S','-o','head_p.o'],check=True)
    O=['head_p.o','hd_p.o','mpv_p.o'];nm=lambda *a:subprocess.run(['llvm-nm',*a],capture_output=True,text=True).stdout
    loc=set(re.findall(r'^\S+ [TBDRtbdr] (\S+)',nm(*O),re.M));und=set(re.findall(r'^\s+U (\S+)',nm('-u',*O),re.M))-loc-{'__bss_start','__bss_end'}
    miss=[u for u in und if u not in S];assert not miss,miss
    open('hd.ld','w').write('\n'.join(f'{u} = 0x{S[u][0]:08X};' for u in sorted(und))+f'\nSECTIONS {{ . = 0x{BASE:08X}; .text : {{ *(.head) *(.text .text.*) *(.rodata .rodata.*) *(.data .data.* .sdata .sdata.*) . = ALIGN(32); }} __bss_start = .; .bss (NOLOAD) : {{ *(.bss .bss.* .sbss .sbss.* COMMON) . = ALIGN(32); }} __bss_end = .; /DISCARD/ : {{ *(.comment) *(.note*) *(.gnu*) *(.eh_frame*) }} }}\n')
    subprocess.run(['ld.lld','-T','hd.ld','-o','hd.elf',*O,'--no-relax'],check=True)
    subprocess.run(['llvm-objcopy','-O','binary','--only-section=.text','hd.elf',out],check=True)
    sym={m[1]:int(m[0],16) for m in re.findall(r'^(\S+) \S (\S+)',nm('hd.elf'),re.M)};n=os.path.getsize(out)
    need=sym['__bss_end']+(2*640*(960+96)+4*320*((960+96)//2))+0x80000+0x20000+0xC000+128
    print('module',n,'bytes, with variables',sym['__bss_end']-BASE,'; memory up to',hex(need));assert need<TOP
    return sym
if __name__=='__main__':build(extra=sys.argv[1:])
