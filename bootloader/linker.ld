ENTRY(_start)

SECTIONS {
    . = 0x80080000;

    .text : {
        * (.text.head)
        * (.text*)
    }

    .data : {
        * (.data*)
    }

    .rodata : {
        * (.rodata*)
    }

    . = ALIGN(8);
    .init_array : {
        __init_array_start = .;
        KEEP(* (.init_array*))
        __init_array_end = .;
    }

    __data_end = .;

    . = ALIGN(8);
    __bss_start = .;
    .bss : {
        * (.bss*)
        * (COMMON)
    }
    . = ALIGN(8);
    __bss_end = .;
}
