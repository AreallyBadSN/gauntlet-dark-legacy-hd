GXBegin = 0x800FE284;
GXSetCullMode = 0x800FE4F8;
an_vtx = 0x800E1804;
back_done = 0x800C5490;
back_old = 0x800C5488;
SECTIONS { . = 0x8010C91C; .text : { *(.text .text.*) *(.rodata .rodata.*) *(.data .data.* .sdata* .bss .bss.* .sbss*) } /DISCARD/ : { *(.comment) *(.note*) *(.gnu*) *(.eh_frame*) } }
