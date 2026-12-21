/* Generic analysis-only layout, deliberately not the vendor address. */
ENTRY(abyss_host)
SECTIONS {
  /* Generic halfword-aligned address for placement checks. */
  .review 0x10002 : SUBALIGN(2) { *(.text.abyss_host) *(.text*) . = ALIGN(4); *(.rodata*) *(.srodata*) }
  ASSERT(abyss_host == 0x10002, "callback must be first")
  .data : { *(.data*) *(.sdata*) }
  .bss : { *(.bss*) *(.sbss*) *(COMMON) }
  ASSERT(SIZEOF(.data)==0 && SIZEOF(.bss)==0, "unexpected writable globals")
  ASSERT(SIZEOF(.review)<=1366, "effect slot capacity exceeded")
}
