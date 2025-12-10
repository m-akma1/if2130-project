#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "paging.h"
#include "../process/process.h"

/**
 * @brief Boot-time kernel page directory that identity maps the first 4 MiB
 *        and maps the same physical range into the higher-half slot 0x300.
 *
 * The loader enables paging with this structure and later user directories are
 * cloned from it so every process inherits the kernel mappings automatically.
 */
__attribute__((aligned(0x1000))) struct PageDirectory _paging_kernel_page_directory = {
    .table = {
        [0] = {
            .flag.present_bit       = 1,
            .flag.write_bit         = 1,
            .flag.use_pagesize_4_mb = 1,
            .lower_address          = 0,
        },
        [0x300] = {
            .flag.present_bit       = 1,
            .flag.write_bit         = 1,
            .flag.use_pagesize_4_mb = 1,
            .lower_address          = 0,
        },
    }
};

/**
 * @brief Global page frame manager state tracking free/busy frames.
 */
static struct PageManagerState page_manager_state = {
    // Reserve page frame 0 (first 4 MiB) for the kernel to avoid overwriting kernel text/data.
    .page_frame_map = {
        [0] = true,
        [1 ... PAGE_FRAME_MAX_COUNT - 1] = false
    },
    .free_page_frame_count = PAGE_FRAME_MAX_COUNT - 1,
};

void update_page_directory_entry(
    struct PageDirectory *page_dir,
    void *physical_addr, 
    void *virtual_addr, 
    struct PageDirectoryEntryFlag flag
) {
    uint32_t page_index = ((uint32_t) virtual_addr >> 22) & 0x3FF;
    page_dir->table[page_index].flag          = flag;
    page_dir->table[page_index].lower_address = ((uint32_t) physical_addr >> 22) & 0x3FF;
    flush_single_tlb(virtual_addr);
}

void flush_single_tlb(void *virtual_addr) {
    asm volatile("invlpg (%0)" : /* <Empty> */ : "b"(virtual_addr): "memory");
}

bool paging_allocate_check(uint32_t amount) {
    return page_manager_state.free_page_frame_count > amount;
}

bool paging_allocate_user_page_frame(struct PageDirectory *page_dir, void *virtual_addr) {

    for(uint32_t i = 0; i < PAGE_FRAME_MAX_COUNT; i++){
        if(!page_manager_state.page_frame_map[i]){
            page_manager_state.page_frame_map[i] = true;
            page_manager_state.free_page_frame_count--;

            struct PageDirectoryEntryFlag PDEUser = {
            .present_bit = true,
            .write_bit = true,
            .us_bit = true,
            .use_pagesize_4_mb = true,
            };
    
            update_page_directory_entry(
                page_dir,
                (void*)(i*PAGE_FRAME_SIZE),
                virtual_addr,
                PDEUser
            );
            return true;
        }
    }
    return false;
}

bool paging_free_user_page_frame(struct PageDirectory *page_dir, void *virtual_addr) {

    uint32_t page_index = ((uint32_t)virtual_addr >> 22) & 0x3FF;
    struct PageDirectoryEntry *entry = &page_dir->table[page_index];

    if(!entry->flag.present_bit){
        return false;
    }

    uint32_t frame_index = entry->lower_address;
    page_manager_state.page_frame_map[frame_index] = false;
    page_manager_state.free_page_frame_count++;
    *((uint32_t*)entry) = 0;

    flush_single_tlb(virtual_addr);

    return true;
}

/**
 * @brief Pool of page directories for process address spaces.
 */
__attribute__((aligned(0x1000))) static struct PageDirectory page_directory_list[PAGING_DIRECTORY_TABLE_MAX_COUNT] = {0};

/**
 * @brief Manager state for process page directories.
 */
static struct {
    bool page_directory_used[PAGING_DIRECTORY_TABLE_MAX_COUNT];
} page_directory_manager = {
    .page_directory_used = {false},
};

struct PageDirectory* paging_create_new_page_directory(void) {
    for (int i = 0; i < PAGING_DIRECTORY_TABLE_MAX_COUNT; i++)
    {
        if (!page_directory_manager.page_directory_used[i]){
            page_directory_manager.page_directory_used[i]=true;
            page_directory_list[i]= _paging_kernel_page_directory;
            return &page_directory_list[i];
        }
        
    }
    
    return NULL;
}

bool paging_free_page_directory(struct PageDirectory *page_dir) {

    for (int i = 0; i < PAGING_DIRECTORY_TABLE_MAX_COUNT; i++)
    {
        if (&page_directory_list[i]==page_dir){
            page_directory_manager.page_directory_used[i]=false;
            if(paging_free_user_page_frame(page_dir,(uint8_t*) 0)){
                return true;
            }
            return false;
        }
        
    }    
    return false;
}

struct PageDirectory* paging_get_current_page_directory_addr(void) {
    uint32_t current_page_directory_phys_addr;
    __asm__ volatile("mov %%cr3, %0" : "=r"(current_page_directory_phys_addr): /* <Empty> */);
    uint32_t virtual_addr_page_dir = current_page_directory_phys_addr + KERNEL_VIRTUAL_ADDRESS_BASE;
    return (struct PageDirectory*) virtual_addr_page_dir;
}

void paging_use_page_directory(struct PageDirectory *page_dir_virtual_addr) {
    uint32_t physical_addr_page_dir = (uint32_t) page_dir_virtual_addr;
    // Additional layer of check & mistake safety net
    if ((uint32_t) page_dir_virtual_addr > KERNEL_VIRTUAL_ADDRESS_BASE)
        physical_addr_page_dir -= KERNEL_VIRTUAL_ADDRESS_BASE;
    __asm__  volatile("mov %0, %%cr3" : /* <Empty> */ : "r"(physical_addr_page_dir): "memory");
}
