#ifndef _PROCESS_H
#define _PROCESS_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "header/cpu/interrupt.h"
#include "header/paging/paging.h"
#include "header/filesystem/ext2.h"

#define PROCESS_NAME_LENGTH_MAX          32
#define PROCESS_PAGE_FRAME_COUNT_MAX     8
#define PROCESS_COUNT_MAX                16

#define KERNEL_RESERVED_PAGE_FRAME_COUNT 4
#define KERNEL_VIRTUAL_ADDRESS_BASE      0xC0000000

/**
 * @brief Virtual base address used when loading the first 4 MiB user page.
 */
#define USER_CODE_VIRTUAL_BASE       ((uint8_t*) 0x00000000)

/**
 * @brief Virtual base reserved for the dedicated 4 MiB user stack page.
 */
#define USER_STACK_VIRTUAL_BASE      ((uint8_t*) 0xBFC00000)

/**
 * @brief Initial user-mode stack pointer (top of stack minus 4 bytes).
 */
#define USER_INITIAL_STACK_POINTER   0xBFFFFFFC

#define CPU_EFLAGS_BASE_FLAG               0x2
#define CPU_EFLAGS_FLAG_CARRY              0x1
#define CPU_EFLAGS_FLAG_PARITY             0x4
#define CPU_EFLAGS_FLAG_AUX_CARRY          0x10
#define CPU_EFLAGS_FLAG_ZERO               0x40
#define CPU_EFLAGS_FLAG_SIGN               0x80
#define CPU_EFLAGS_FLAG_TRAP               0x100
#define CPU_EFLAGS_FLAG_INTERRUPT_ENABLE   0x200
#define CPU_EFLAGS_FLAG_DIRECTION          0x400
#define CPU_EFLAGS_FLAG_OVERFLOW           0x800
#define CPU_EFLAGS_FLAG_IO_PRIVILEGE       0x3000
#define CPU_EFLAGS_FLAG_NESTED_TASK        0x4000
#define CPU_EFLAGS_FLAG_MODE               0x8000
#define CPU_EFLAGS_FLAG_RESUME             0x10000
#define CPU_EFLAGS_FLAG_VIRTUAL_8086       0x20000
#define CPU_EFLAGS_FLAG_ALIGNMENT_CHECK    0x40000
#define CPU_EFLAGS_FLAG_VINTERRUPT_FLAG    0x80000
#define CPU_EFLAGS_FLAG_VINTERRUPT_PENDING 0x100000
#define CPU_EFLAGS_FLAG_CPUID_INSTRUCTION  0x200000
#define CPU_EFLAGS_FLAG_AES_SCHEDULE_LOAD  0x40000000
#define CPU_EFLAGS_FLAG_ALTER_INSTRUCTION  0x80000000

// Return code constant for process_create_user_process()
#define PROCESS_CREATE_SUCCESS                   0
#define PROCESS_CREATE_FAIL_MAX_PROCESS_EXCEEDED 1
#define PROCESS_CREATE_FAIL_INVALID_ENTRYPOINT   2
#define PROCESS_CREATE_FAIL_NOT_ENOUGH_MEMORY    3
#define PROCESS_CREATE_FAIL_FS_READ_FAILURE      4

/**
 * Contain information needed for task to be able to get interrupted and resumed later
 *
 * @param cpu                         All CPU register state
 * @param eip                         CPU instruction counter to resume execution
 * @param eflags                      Flag register to load before resuming the execution
 * @param page_directory_virtual_addr CPU register CR3, containing pointer to active page directory
 */
struct Context {
    struct CPURegister cpu;
    uint32_t eip;
    uint32_t cs;
    uint32_t eflags;
    uint32_t esp;
    uint32_t ss;
    struct PageDirectory *page_directory_virtual_addr;
};

typedef enum PROCESS_STATE {
    READY,
    RUNNING,
    TERMINATED
} PROCESS_STATE;


/**
 * Structure data containing information about a process
 *
 * @param metadata Process metadata, contain various information about process
 * @param context  Process context used for context saving & switching
 * @param memory   Memory used for the process
 */
struct ProcessControlBlock {
    struct {
        uint32_t pid;
        PROCESS_STATE state;
        char name[8];
    } metadata;
    struct Context context; 
    struct {
        void     *virtual_addr_used[PROCESS_PAGE_FRAME_COUNT_MAX];
        uint32_t page_frame_used_count;
    } memory;
};

struct processManagerState{
    int active_process_count;
    bool active[PROCESS_COUNT_MAX];
};
extern struct processManagerState process_manager_state;
extern struct ProcessControlBlock _process_list[PROCESS_COUNT_MAX];

/**
 * @brief Get the PCB for the process currently marked as RUNNING.
 *
 * @return Pointer to the running PCB or NULL if no process is active.
 */
struct ProcessControlBlock* process_get_current_running_pcb_pointer(void);

/**
 * @brief Load an EXT2 executable into a fresh address space and enqueue it.
 *
 * The routine allocates a PCB slot, clones the kernel page directory, maps
 * 4 MiB frames for code/data and the high user stack, loads the binary using
 * the supplied EXT2 request, and seeds the initial CPU context so the
 * scheduler can perform a ring-3 context switch.
 *
 * @note This procedure assumes no reentrancy in ISR context.
 * @param request EXT2 read request describing the executable to load.
 * @return PROCESS_CREATE_* status code describing the result.
 */
int32_t process_create_user_process(struct EXT2DriverRequest request);

/**
 * @brief Destroy a process, release its frames, and recycle the PCB slot.
 *
 * @param pid Process identifier to tear down.
 * @return true if destruction succeeds; false if the PID is unknown.
 */
bool process_destroy(uint32_t pid);

/**
 * @brief Spawn a program referenced by `name` under `parent_inode`.
 */
int32_t exec(uint32_t parent_inode, char name[]);

/**
 * @brief Terminate a process by PID (user-facing syscall helper).
 */
bool kill(uint32_t pid);

/**
 * @brief Dump active process names to the framebuffer (debug helper).
 */
void ps(void);
#endif