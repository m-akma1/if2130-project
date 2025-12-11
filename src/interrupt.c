#include "header/cpu/interrupt.h"
#include "header/driver/keyboard.h"
#include "header/cpu/gdt.h"
#include "header/filesystem/ext2.h"
#include "header/filesystem/syscall_bridge.h"
#include "header/stdlib/string.h"
#include "header/text/framebuffer.h"
#include "header/process/scheduler.h"
#include "header/cmos/cmos.h"

void io_wait(void) {
    out(0x80, 0);
}

void pic_ack(uint8_t irq) {
    if (irq >= 8) out(PIC2_COMMAND, PIC_ACK);
    out(PIC1_COMMAND, PIC_ACK);
}

void pic_remap(void) {
    // Starts the initialization sequence in cascade mode
    out(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4); 
    io_wait();
    out(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4);
    io_wait();
    out(PIC1_DATA, PIC1_OFFSET); // ICW2: Master PIC vector offset
    io_wait();
    out(PIC2_DATA, PIC2_OFFSET); // ICW2: Slave PIC vector offset
    io_wait();
    out(PIC1_DATA, 0b0100); // ICW3: tell Master PIC, slave PIC at IRQ2 (0000 0100)
    io_wait();
    out(PIC2_DATA, 0b0010); // ICW3: tell Slave PIC its cascade identity (0000 0010)
    io_wait();

    out(PIC1_DATA, ICW4_8086);
    io_wait();
    out(PIC2_DATA, ICW4_8086);
    io_wait();

    // Disable all interrupts
    out(PIC1_DATA, PIC_DISABLE_ALL_MASK);
    out(PIC2_DATA, PIC_DISABLE_ALL_MASK);
}
void activate_keyboard_interrupt(void) {
    out(PIC1_DATA, in(PIC1_DATA) & ~(1 << IRQ_KEYBOARD));
}
static void syscall(struct InterruptFrame frame) {
    switch (frame.cpu.general.eax) {
        case SYSCALL_FS_READ:
            *((uint32_t*) frame.cpu.general.ecx) = fs_syscall_read((struct EXT2DriverRequest*) frame.cpu.general.ebx);
            break;
        case SYSCALL_FS_READ_DIR:
            *((uint32_t*) frame.cpu.general.ecx) = fs_syscall_read_dir((struct EXT2DriverRequest*) frame.cpu.general.ebx);
            break;
        case SYSCALL_FS_WRITE:
            *((uint32_t*) frame.cpu.general.ecx) = fs_syscall_write((struct EXT2DriverRequest*) frame.cpu.general.ebx);
            break;
        case SYSCALL_FS_DELETE:
            *((uint32_t*) frame.cpu.general.ecx) = fs_syscall_delete((struct EXT2DriverRequest*) frame.cpu.general.ebx);
            break;
        case SYSCALL_KEYBOARD_BUFFER:
            get_keyboard_buffer(
                (char*) frame.cpu.general.ebx,
                (uint16_t*) frame.cpu.general.ecx
            );
            break;
        case SYSCALL_PUTCHAR:
            framebuffer_putchar((char) frame.cpu.general.ebx);
            break;
        case SYSCALL_FRAMEBUFFER_PUTS:
            puts(
                (char*) frame.cpu.general.ebx, 
                (struct FBAttribute*) frame.cpu.general.ecx, 
                (uint16_t) frame.cpu.general.edx
            ); 
            break;
        case SYSCALL_FRAMEBUFFER_GET_CURSOR:
            if (frame.cpu.general.ebx != 0) {
                *((uint16_t*) frame.cpu.general.ebx) = get_cursor_position();
            }
            break;
        case SYSCALL_FRAMEBUFFER_SET_CURSOR: {
                uint16_t pos = (uint16_t) frame.cpu.general.ebx;
                framebuffer_set_cursor((uint8_t) (pos / 80), (uint8_t) (pos % 80));
            }
            break;
        case SYSCALL_KEYBOARD_ACTIVATE: 
            keyboard_state_activate();
            break;
        case SYSCALL_PROCESS_LIST:
            ps();    
            break;
        case SYSCALL_PROCESS_EXEC:
            exec(frame.cpu.general.ebx,(char *)frame.cpu.general.ecx);
            break;
        case SYSCALL_PROCESS_KILL:
            kill(frame.cpu.general.ebx);
            break;
        case SYSCALL_FS_RENAME:
            *((uint32_t*) frame.cpu.general.ecx) = fs_syscall_rename((struct EXT2DriverRequest*) frame.cpu.general.ebx);
            break;
        case SYSCALL_FS_OPEN:
        case SYSCALL_FS_CLOSE:
            *((uint32_t*) frame.cpu.general.ecx) = (uint32_t) -1;
            break;
        case SYSCALL_RTC_READ:
            read_rtc((struct Time*) frame.cpu.general.ebx);
            break;
    }
}

void main_interrupt_handler(struct InterruptFrame frame){
    switch (frame.int_number)
    {
    case PIC1_OFFSET + IRQ_KEYBOARD:
        keyboard_isr();
        pic_ack(IRQ_KEYBOARD);
        break;
    case 0x30:
        syscall(frame);
        break;
    case PIC1_OFFSET + IRQ_TIMER:
        timeInterrupt(frame);
        break;
    case 0x80:
        break;
    default:
        break;
    }
}

struct TSSEntry _interrupt_tss_entry = {
    .ss0  = GDT_KERNEL_DATA_SEGMENT_SELECTOR,
};

void set_tss_kernel_current_stack(void) {
    uint32_t stack_ptr;
    // Reading base stack frame instead esp
    __asm__ volatile ("mov %%ebp, %0": "=r"(stack_ptr) : /* <Empty> */);
    // Add 8 because 4 for ret address and other 4 is for stack_ptr variable
    _interrupt_tss_entry.esp0 = stack_ptr + 8; 
}
