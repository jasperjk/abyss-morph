/* Generic analysis-only layout, deliberately not the vendor address. */
ENTRY(abyss_host)
SECTIONS {
  . = 0x10000;
  .review : { *(.text*) *(.rodata*) *(.srodata*) }
  .data : { *(.data*) *(.sdata*) }
  .bss : { *(.bss*) *(.sbss*) *(COMMON) }
  ASSERT(SIZEOF(.data)==0 && SIZEOF(.bss)==0, "unexpected writable globals")
  ASSERT(SIZEOF(.review)<=1366, "effect slot capacity exceeded")
}
