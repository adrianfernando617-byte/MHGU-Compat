OUTPUT_FORMAT(elf32-littlearm)
OUTPUT_ARCH(arm)
ENTRY(forge_onLoad)
PHDRS {
    text PT_LOAD FLAGS(5);
    ro PT_LOAD FLAGS(4);
    data PT_LOAD FLAGS(6);
    dynamic PT_DYNAMIC FLAGS(6);
}
SECTIONS {
    . = 0;
    .header : { LONG(0); LONG(__mod0); . = 0x80; } :text
    .text : { *(.text .text.*) *(.plt .plt.*) } :text
    __text_end = .;
    . = ALIGN(0x1000);
    __ro_start = .;
    .rodata : {
        __mod0 = .;
        LONG(0x30444f4d); LONG(_DYNAMIC - __mod0);
        LONG(__bss_start - __mod0); LONG(__bss_end - __mod0);
        LONG(0); LONG(0); LONG(0);
        *(.rodata .rodata.*)
    } :ro
    .dynsym : { *(.dynsym) } :ro
    .dynstr : { *(.dynstr) } :ro
    .hash : { *(.hash) } :ro
    .rel.dyn : { *(.rel.dyn) } :ro
    .rel.plt : { *(.rel.plt) } :ro
    __ro_end = .;
    . = ALIGN(0x1000);
    __data_start = .;
    .data : { *(.data .data.*) } :data
    .dynamic : { *(.dynamic) } :data :dynamic
    .got : { *(.got .got.*) } :data
    __data_end = .;
    .bss (NOLOAD) : {
        __bss_start = .; *(.bss .bss.* COMMON) __bss_end = .;
    } :data
    /DISCARD/ : { *(.ARM.exidx* .ARM.extab* .eh_frame* .comment .note*) }
}
