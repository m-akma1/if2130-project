#include "header/cpu/gdt.h"
#include "header/cpu/interrupt.h"
/**
 * global_descriptor_table, predefined GDT.
 * Initial SegmentDescriptor already set properly according to Intel Manual & OSDev.
 * Table entry : [{Null Descriptor}, {Kernel Code}, {Kernel Data (variable, etc)}, ...].
 */

 /*
    Notes
    keernel code seg
    0x00000000
    limit L 0xFFFFF
 
 */
struct GlobalDescriptorTable global_descriptor_table = {
    .table = {
        {   
            // NULL Descriptor
            .segment_low    = 0,
            .base_low       = 0,
            .base_mid       = 0,
            .type_bit       = 0,
            .non_system     = 0,
            .dpl            = 0,
            .p              = 0,
            .segment_limit  = 0,
            .avl            = 0,
            .l              = 0,
            .db             = 0,
            .g              = 0,
            .base_high      = 0,

        },
        {
            // Kernel code segment
            .segment_low    = 0xFFFF,
            .base_low       = 0x0000,
            .base_mid       = 0x00,
            .type_bit       = 0xA, // code not accessed, readable, not conforming
            .non_system     = 1,
            .dpl            = 0,
            .p              = 1,
            .segment_limit  = 0xF,  // sisa dari max 0xFFFFF (ada 5 F) limit
            .avl            = 0,
            .l              = 0,
            .db             = 1,
            .g              = 1,
            .base_high      = 0,
        },
        {
            // kernel data 
            .segment_low    = 0xFFFF,
            .base_low       = 0x0000,
            .base_mid       = 0x00,
            .type_bit       = 0x2, // data not accessed, writeable, direction up
            .non_system     = 1,
            .dpl            = 0,
            .p              = 1,
            .segment_limit  = 0xF,  // sisa dari max 0xFFFFF (ada 5 F) limit
            .avl            = 0,
            .l              = 0,
            .db             = 1,
            .g              = 1,
            .base_high      = 0,
        },
        {
            // user code segment
            .segment_low    = 0xFFFF,
            .base_low       = 0x0000,
            .base_mid       = 0x00,
            .type_bit       = 0xA, // code not accessed, readable, not conforming
            .non_system     = 1,
            .dpl            = 0x3,
            .p              = 1,
            .segment_limit  = 0xF,  // sisa dari max 0xFFFFF (ada 5 F) limit
            .avl            = 0,
            .l              = 0,
            .db             = 1,
            .g              = 1,
            .base_high      = 0,
        },
        {
            // user data 
            .segment_low    = 0xFFFF,
            .base_low       = 0x0000,
            .base_mid       = 0x00,
            .type_bit       = 0x2, // data not accessed, writeable, direction up
            .non_system     = 1,
            .dpl            = 0x3,
            .p              = 1,
            .segment_limit  = 0xF,  // sisa dari max 0xFFFFF (ada 5 F) limit
            .avl            = 0,
            .l              = 0,
            .db             = 1,
            .g              = 1,
            .base_high      = 0,
        },
        {
            .segment_limit      = (sizeof(struct TSSEntry) & (0xF << 16)) >> 16,
            .segment_low       = sizeof(struct TSSEntry),
            .base_high         = 0,
            .base_mid          = 0,
            .base_low          = 0,
            .non_system        = 0,    // S bit
            .type_bit          = 0x9,
            .dpl               = 0,    // DPL
            .p                 = 1,    // P bit
            .db                = 1,    // D/B bit
            .l                 = 0,    // L bit
            .g                 = 0,    // G bit
        },
        {0}

    }
};

/**
 * _gdt_gdtr, predefined system GDTR. 
 * GDT pointed by this variable is already set to point global_descriptor_table above.
 * From: https://wiki.osdev.org/Global_Descriptor_Table, GDTR.size is GDT size minus 1.
 */
struct GDTR _gdt_gdtr = {
    // TODO : Implement, this GDTR will point to global_descriptor_table. 
    //        Use sizeof operator
    .size   = sizeof(global_descriptor_table) - 1,
    .address = &global_descriptor_table
};

void gdt_install_tss(void) {
    uint32_t base = (uint32_t) &_interrupt_tss_entry;
    global_descriptor_table.table[5].base_high = (base & (0xFF << 24)) >> 24;
    global_descriptor_table.table[5].base_mid  = (base & (0xFF << 16)) >> 16;
    global_descriptor_table.table[5].base_low  = base & 0xFFFF;
}
