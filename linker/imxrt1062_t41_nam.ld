MEMORY
{
	ITCM (rwx):  ORIGIN = 0x00000000, LENGTH = 512K
	DTCM (rwx):  ORIGIN = 0x20000000, LENGTH = 512K
	RAM (rwx):   ORIGIN = 0x20200000, LENGTH = 512K
	FLASH (rwx): ORIGIN = 0x60000000, LENGTH = 7936K
	ERAM (rwx):  ORIGIN = 0x70000000, LENGTH = 32768K
}

ENTRY(ImageVectorTable)

SECTIONS
{
	.text.headers : {
		KEEP(*(.flashconfig))
		FILL(0xFF)
		. = ORIGIN(FLASH) + 0x1000;
		KEEP(*(.ivt))
		KEEP(*(.bootdata))
		. = ALIGN(1024);
	} > FLASH

	.text.code : {
		KEEP(*(.startup))
		*startup.c.o*(.ARM.extab.flashmem*)
		*startup.c.o*(.ARM.exidx.flashmem*)
		*startup.c.o*(.ARM.extab.startup*)
		*startup.c.o*(.ARM.exidx.startup*)
		*(.flashmem*)
		*(.ARM.extab.flashmem*)
		*(.ARM.exidx.flashmem*)
		*(.ARM.extab.startup*)
		*(.ARM.exidx.startup*)
		*eh_personality.o(.text*)
		*eh_personality.o(.ARM.extab*)
		*eh_personality.o(.ARM.exidx*)
		*unwind*.o(.text*)
		*unwind*.o(.ARM.extab*)
		*unwind*.o(.ARM.exidx*)
		*locale*.o(.text*)
		*locale*.o(.ARM.extab*)
		*locale*.o(.ARM.exidx*)
		*cxx*.o(.text*)
		*cxx*.o(.ARM.extab*)
		*cxx*.o(.ARM.exidx*)
		*eh_*.o(.text*)
		*eh_*.o(.ARM.extab*)
		*eh_*.o(.ARM.exidx*)
		*ios*.o(.text*)
		*ios*.o(.ARM.extab*)
		*ios*.o(.ARM.exidx*)
		*system_error.o(.text*)
		*system_error.o(.ARM.extab*)
		*system_error.o(.ARM.exidx*)
		*new_op*.o(.text*)
		*new_op*.o(.ARM.extab*)
		*new_op*.o(.ARM.exidx*)
		*vterminate.o(.text*)
		*vterminate.o(.ARM.extab*)
		*vterminate.o(.ARM.exidx*)
		*/src/*.o(.text*)
		*/src/*.o(.rodata*)
		*/src/*.o(.ARM.extab*)
		*/src/*.o(.ARM.exidx*)
		*(.text*)
		*(.ARM.extab.text*)
		*(.ARM.exidx.text*)
		*(.gnu.linkonce.armexidx.*)
		. = ALIGN(4);
		KEEP(*(.init))
		__preinit_array_start = .;
		KEEP (*(.preinit_array))
		__preinit_array_end = .;
		__init_array_start = .;
		KEEP (*(.init_array))
		__init_array_end = .;
		. = ALIGN(4);
	} > FLASH

	.text.progmem : {
		*(.progmem*)
		. = ALIGN(4);
	} > FLASH

	.text.itcm : {
		. = . + 32; /* MPU to trap NULL pointer deref */
		*(.fastrun)
		. = ALIGN(16);
	} > ITCM  AT> FLASH

	.ARM.exidx : {
		__exidx_start = .;
		*(EXCLUDE_FILE(*/src/*.o *eh_personality.o *unwind*.o *locale*.o *cxx*.o *eh_*.o *ios*.o *system_error.o *new_op*.o *vterminate.o) .ARM.exidx* .gnu.linkonce.armexidx.*)
		__exidx_end = .;
	} > ITCM  AT> FLASH

	.data : {
		*(.endpoint_queue)   
		*(SORT_BY_ALIGNMENT(SORT_BY_NAME(.rodata*)))
		*(SORT_BY_ALIGNMENT(SORT_BY_NAME(.data*)))
		KEEP(*(.vectorsram))
	} > DTCM  AT> FLASH

	.bss ALIGN(4) : {
		*(SORT_BY_ALIGNMENT(SORT_BY_NAME(.bss*)))
		*(SORT_BY_ALIGNMENT(SORT_BY_NAME(COMMON)))
		. = ALIGN(32);
		. = . + 32; /* MPU to trap stack overflow */
	} > DTCM

	.bss.dma (NOLOAD) : {
		*(.hab_log)
		*(.dmabuffers)
		. = ALIGN(32);
	} > RAM

	.bss.extram (NOLOAD) : {
		*(SORT_BY_ALIGNMENT(SORT_BY_NAME(.externalram)))
		. = ALIGN(32);
	} > ERAM

	.text.csf : {
		FILL(0xFF)
		. = ALIGN(1024);
		KEEP(*(.csf))
		__text_csf_end = .;
	} > FLASH

	_stext = ADDR(.text.itcm);
	_etext = ADDR(.text.itcm) + SIZEOF(.text.itcm) + SIZEOF(.ARM.exidx);
	_stextload = LOADADDR(.text.itcm);

	_sdata = ADDR(.data);
	_edata = ADDR(.data) + SIZEOF(.data);
	_sdataload = LOADADDR(.data);

	_sbss = ADDR(.bss);
	_ebss = ADDR(.bss) + SIZEOF(.bss);

	_heap_start = ADDR(.bss.dma) + SIZEOF(.bss.dma);
	_heap_end = ORIGIN(RAM) + LENGTH(RAM);

	_extram_start = ADDR(.bss.extram);
	_extram_end = ADDR(.bss.extram) + SIZEOF(.bss.extram);

	_itcm_block_count = (SIZEOF(.text.itcm) + SIZEOF(.ARM.exidx) + 0x7FFF) >> 15;
	_flexram_bank_config = 0xAAAAAAAA | ((1 << (_itcm_block_count * 2)) - 1);
	_estack = ORIGIN(DTCM) + ((16 - _itcm_block_count) << 15);

	_flashimagelen = __text_csf_end - ORIGIN(FLASH);
	_teensy_model_identifier = 0x25;

	.debug_info     0 : { *(.debug_info) }
	.debug_abbrev   0 : { *(.debug_abbrev) }
	.debug_line     0 : { *(.debug_line) }
	.debug_frame    0 : { *(.debug_frame) }
	.debug_str      0 : { *(.debug_str) }
	.debug_loc      0 : { *(.debug_loc) }

}
