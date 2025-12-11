#include "header/process/process.h"
#include "header/process/scheduler.h"
#include "header/paging/paging.h"
#include "header/stdlib/string.h"
#include "header/cpu/gdt.h"
#include "header/text/framebuffer.h"

/** Monotonically increasing PID assigned to new PCBs. */
static uint32_t newest_pid = 0;
struct processManagerState process_manager_state={
    .active={0},
    .active_process_count=0
};
struct ProcessControlBlock _process_list[PROCESS_COUNT_MAX];

/**
 * @brief Round up division to determine the number of frames required.
 */
static int ceil_div(int target, int divisor){
    if(target%divisor==0){
        return target/divisor;
    } else{
        return (target/divisor)+1;
    }
}

struct ProcessControlBlock* process_get_current_running_pcb_pointer(void){
    for (int i = 0; i < PROCESS_COUNT_MAX; i++)
    {
        if((_process_list[i].metadata.state == RUNNING)){
            return &_process_list[i];
        }
    }
    return 0;

}

uint32_t process_list_get_inactive_index(){
    for (int i = 0; i < PROCESS_COUNT_MAX; i++)
    {
        if(!(process_manager_state.active[i])){
            return i;
        }
    }
    return 0;
}

int32_t process_create_user_process(struct EXT2DriverRequest request) {
    int32_t retcode = PROCESS_CREATE_SUCCESS; 
    if (process_manager_state.active_process_count >= PROCESS_COUNT_MAX) {
        retcode = PROCESS_CREATE_FAIL_MAX_PROCESS_EXCEEDED;
        goto exit_cleanup;
    }

    // Ensure entrypoint is not located at kernel's section at higher half
    if ((uint32_t) request.buf >= KERNEL_VIRTUAL_ADDRESS_BASE) {
        retcode = PROCESS_CREATE_FAIL_INVALID_ENTRYPOINT;
        goto exit_cleanup;
    }

    // Check whether memory is enough for the executable and additional frame for user stack
    uint32_t page_frame_count_needed = ceil_div(request.buffer_size + PAGE_FRAME_SIZE, PAGE_FRAME_SIZE);
    if (!paging_allocate_check(page_frame_count_needed) || page_frame_count_needed > PROCESS_PAGE_FRAME_COUNT_MAX) {
        retcode = PROCESS_CREATE_FAIL_NOT_ENOUGH_MEMORY;
        goto exit_cleanup;
    }

    // Process PCB 
    uint32_t p_index = process_list_get_inactive_index();
    struct ProcessControlBlock *new_pcb = &(_process_list[p_index]);

    new_pcb->metadata.pid = newest_pid;
    newest_pid++;
    process_manager_state.active[p_index]=true;
    process_manager_state.active_process_count++;

    struct PageDirectory *oldpg=paging_get_current_page_directory_addr();
    new_pcb->context.page_directory_virtual_addr=paging_create_new_page_directory();
    paging_allocate_user_page_frame(new_pcb->context.page_directory_virtual_addr, USER_CODE_VIRTUAL_BASE);
    new_pcb->memory.virtual_addr_used[0]=USER_CODE_VIRTUAL_BASE;
    paging_allocate_user_page_frame(new_pcb->context.page_directory_virtual_addr, USER_STACK_VIRTUAL_BASE);
    new_pcb->memory.virtual_addr_used[1]=USER_STACK_VIRTUAL_BASE;
    new_pcb->memory.page_frame_used_count=2;
    paging_use_page_directory(new_pcb->context.page_directory_virtual_addr);
    // read the file to memory
    uint32_t res_code = read(request);
    if(!!res_code){
        retcode = PROCESS_CREATE_FAIL_FS_READ_FAILURE;
        goto exit_cleanup;
    }
    paging_use_page_directory(oldpg);
    memcpy(new_pcb->metadata.name,request.name,request.name_len+1);
    new_pcb->metadata.name[request.name_len+1]='\0';
    new_pcb->metadata.state = READY;
    
    new_pcb->context.cpu.index.edi = 0;
    new_pcb->context.cpu.index.esi = 0;
    new_pcb->context.cpu.stack.ebp = 0;
    new_pcb->context.cpu.stack.esp = USER_INITIAL_STACK_POINTER;
    new_pcb->context.cpu.general.ebx = 0;
    new_pcb->context.cpu.general.edx = 0;
    new_pcb->context.cpu.general.ecx = 0;
    new_pcb->context.cpu.general.eax = 0;
    
    new_pcb->context.cpu.segment.gs = 0x20 | 0x3; 
    new_pcb->context.cpu.segment.fs = 0x20 | 0x3;
    new_pcb->context.cpu.segment.es = 0x20 | 0x3;
    new_pcb->context.cpu.segment.ds = 0x20 | 0x3;
    
    new_pcb->context.eip = (uint32_t) request.buf; 
    new_pcb->context.cs = 0x18 | 0x3; 
    new_pcb->context.eflags = CPU_EFLAGS_BASE_FLAG | CPU_EFLAGS_FLAG_INTERRUPT_ENABLE;
    new_pcb->context.esp = USER_INITIAL_STACK_POINTER;
    new_pcb->context.ss = 0x20 | 0x3; 
    
    addtoqueue(new_pcb);
exit_cleanup:
    return retcode;
}

bool process_destroy(uint32_t pid){
    for (int i = 0; i < PROCESS_COUNT_MAX; i++)
    {
        if((_process_list[i].metadata.pid == pid)){
            _process_list[i].metadata.state=TERMINATED;
            for(int j=0; j< PROCESS_PAGE_FRAME_COUNT_MAX; j++){
                paging_free_user_page_frame(_process_list[i].context.page_directory_virtual_addr, _process_list[i].memory.virtual_addr_used[j]);
            }
            paging_free_page_directory(_process_list[i].context.page_directory_virtual_addr);
            process_manager_state.active[i]=false;
            process_manager_state.active_process_count--;
            return true;
        }
    }
   return false;
}
int32_t exec(uint32_t parent_inode,char name[]){
    int len= strlen(name);
    char temp[len+1];
    memcpy(temp,name,len);
    struct EXT2DriverRequest request = {
        .buf                   = (uint8_t*) 0,
        .name                  = temp,
        .parent_inode          = parent_inode,
        .buffer_size           = 0x100000,
        .name_len              = len,
    };
    return process_create_user_process(request);
}
bool kill(uint32_t pid){
    return process_destroy(pid);
}

void ps(void){
struct FBAttribute yes={
    .color=FRAMEBUFFER_ATTR_DEFAULT,
        .len=28,
        .Atcursor=1
    };
    puts("currently running process:\n",&yes,0);
    for (int i = 0; i < PROCESS_COUNT_MAX; i++)
    {
        if((process_manager_state.active[i])){
            yes.len=7;
            puts(_process_list[i].metadata.name,&yes,0);
            yes.len=1;
            puts("\n",&yes,0);
        }
    }
}
