/*
 * CH32V305_RAVEN61_APP.ld — Raven61 (CH32V305RBT6) 순정 부트로더 위 앱 링커 스크립트
 *
 * Flash 지도 (Raven61WebDriver/docs/custom-firmware.md §1):
 *   0x08000000 ~ 0x08004FFF   순정 부트로더 (20 KB) — 절대 수정 금지
 *   0x08005000 ~ 0x0801FFFF   본 앱 (108 KB, 제로 웨이트)
 *   0x08020000                신원 페이지 (F5 19 D0 FE 10 01) — mkimage_raven61.py
 *   0x08020100                전역 설정 (bit0 = 부트로더 진입 요청)
 *   0x08020300 ~ 0x08022FFF   순정 사용자 설정 (보존)
 *   0x08024000 ~ 0x0803FFFF   wish-he 비휘발성 저장소 (112 KB)
 */

ENTRY(_start)

_stack_size = 0x0800;   /* 2 KB */
_heap_size  = 0x0200;   /* 512 B */

PROVIDE(_stack_size = _stack_size);

MEMORY
{
    FLASH (rx) : ORIGIN = 0x08005000, LENGTH = 108K
    RAM  (xrw) : ORIGIN = 0x20000000, LENGTH = 32K
}

SECTIONS
{
    _fw_flash_begin = ORIGIN(FLASH);

    .init :
    {
        _sinit = .;
        . = ALIGN(4);
        KEEP(*(SORT_NONE(.init)))
        . = ALIGN(4);
        _einit = .;
    } >FLASH AT>FLASH

    /* QingKe 벡터 테이블 (64바이트 정렬) */
    .vector :
    {
        . = ALIGN(64);
        KEEP(*(.vector))
        . = ALIGN(64);
    } >FLASH AT>FLASH

    /* 이미지 태그 (hw.c 의 firm_tag) */
    .tag :
    {
        . = ALIGN(4);
        KEEP(*(.tag))
        . = ALIGN(4);
    } >FLASH AT>FLASH

    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text.*)
        *(.fast)
        *(.fast.*)
        *(.rodata)
        *(.rodata*)
        *(.srodata.cst16)
        *(.srodata.cst8)
        *(.srodata.cst4)
        *(.srodata.cst2)
        *(.srodata .srodata.*)
        *(.gnu.linkonce.t.*)
        . = ALIGN(4);
    } >FLASH AT>FLASH

    .fini :
    {
        KEEP(*(SORT_NONE(.fini)))
        . = ALIGN(4);
    } >FLASH AT>FLASH

    .version :
    {
        . = ALIGN(4);
        KEEP(*(.version))
        . = ALIGN(4);
    } >FLASH AT>FLASH

    PROVIDE(__etext = .);
    PROVIDE(_etext = .);
    PROVIDE(etext = .);

    .preinit_array :
    {
        PROVIDE_HIDDEN(__preinit_array_start = .);
        KEEP(*(.preinit_array))
        PROVIDE_HIDDEN(__preinit_array_end = .);
    } >FLASH AT>FLASH

    .init_array :
    {
        PROVIDE_HIDDEN(__init_array_start = .);
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*) SORT_BY_INIT_PRIORITY(.ctors.*)))
        KEEP(*(.init_array EXCLUDE_FILE(*crtbegin.o *crtbegin?.o *crtend.o *crtend?.o) .ctors))
        PROVIDE_HIDDEN(__init_array_end = .);
    } >FLASH AT>FLASH

    .fini_array :
    {
        PROVIDE_HIDDEN(__fini_array_start = .);
        KEEP(*(SORT_BY_INIT_PRIORITY(.fini_array.*) SORT_BY_INIT_PRIORITY(.dtors.*)))
        KEEP(*(.fini_array EXCLUDE_FILE(*crtbegin.o *crtbegin?.o *crtend.o *crtend?.o) .dtors))
        PROVIDE_HIDDEN(__fini_array_end = .);
    } >FLASH AT>FLASH

    .dalign :
    {
        . = ALIGN(4);
        PROVIDE(_data_vma = .);
    } >RAM AT>FLASH

    .dlalign :
    {
        . = ALIGN(4);
        PROVIDE(_data_lma = .);
    } >FLASH AT>FLASH

    .data :
    {
        *(.gnu.linkonce.r.*)
        *(.data .data.*)
        *(.gnu.linkonce.d.*)
        . = ALIGN(8);
        PROVIDE(__global_pointer$ = . + 0x800);
        *(.sdata .sdata.*)
        *(.sdata2.*)
        *(.gnu.linkonce.s.*)

        /* MODULE_DEF 테이블 (src/ap/modules/module.c) */
        . = ALIGN(4);
        _smodule = .;
        KEEP(*(.module))
        KEEP(*(.module*))
        _emodule = .;

        . = ALIGN(4);
        PROVIDE(_edata = .);
    } >RAM AT>FLASH

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        PROVIDE(_sbss = .);
        *(.sbss*)
        *(.gnu.linkonce.sb.*)
        *(.bss*)
        *(.gnu.linkonce.b.*)
        *(.noncacheable)
        *(.noncacheable.*)
        *(.ahb_sram)
        *(.ahb_sram.*)
        *(COMMON*)
        . = ALIGN(4);
        PROVIDE(_ebss = .);
    } >RAM

    /* 리셋 후 보존 영역 (ch32v305_it.c fault_log, log.c log_ram) */
    .noinit (NOLOAD) :
    {
        . = ALIGN(4);
        __noinit_start__ = .;
        KEEP(*(.noinit))
        KEEP(*(.noinit.*))
        . = ALIGN(4);
        __noinit_end__ = .;
    } >RAM

    .heap (NOLOAD) :
    {
        . = ALIGN(4);
        __heap_start__ = .;
        . += _heap_size;
        . = ALIGN(4);
        __heap_end__ = .;
    } >RAM

    PROVIDE(_end = __heap_end__);
    PROVIDE(end = __heap_end__);

    .stack ORIGIN(RAM) + LENGTH(RAM) - _stack_size (NOLOAD) :
    {
        . = ALIGN(16);
        _susrstack = .;
        . += _stack_size;
        . = ALIGN(16);
        PROVIDE(_eusrstack = .);
    } >RAM

    ASSERT((__heap_end__ <= _susrstack), "****** FAILED! RAM overflow (heap/bss collides with stack)! ******")
}
