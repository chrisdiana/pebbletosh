/* Native C uses explicit bounded setjmp/longjmp, never EHABI stack unwinding.
 * Clang emits cantunwind index records even with unwind generation disabled.
 * Pebble's SDK loader only loads header/text/data/bss; discard these records.
 */
SECTIONS { /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) } }
