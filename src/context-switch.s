global process_context_switch

process_context_switch:
    add esp, 0x04 ;pindahkan esp ke base address struct
    
    popad ;it pop to all the register (urutannya sesuai struct njir)
    ;pop segment registers
    pop gs
    pop fs
    pop es
    pop ds

    iret ;iret will pop eip,cs,eflags,esp, and ss (sesuai urutan di struct context)