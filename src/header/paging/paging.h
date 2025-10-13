#ifndef _PAGING_DEFINITION_H
#define _PAGING_DEFINITION_H

#include <stdint.h>

/* --- Process-related Memory Management --- */
#define PAGING_DIRECTORY_TABLE_MAX_COUNT 32
#define PAGE_ENTRY_COUNT 1024u
#define PAGE_FRAME_SIZE (1 << (2 + 10 + 10)) // 4 MB


struct PageDirectoryEntryFlag
{
    uint8_t present_bit      : 1; // Present bit
    uint8_t rw_bit           : 1; 
    uint8_t us               : 1;
    uint8_t pwt              : 1;
    uint8_t pcd              : 1;
    uint8_t accessed         : 1;
    uint8_t dirty            : 1;
    uint8_t pageSize         : 1;
} __attribute__((packed));

struct PageDirectoryEntry
{
    struct PageDirectoryEntryFlag flag;
    uint32_t global     : 1; 
    uint32_t ignored9   : 3;
    uint32_t pat        : 1;
    uint32_t address    : 4;
    uint32_t reserved   : 5;
    uint32_t frame      : 10;    
} __attribute__((packed));


/**
 * Create new page directory prefilled with 1 page directory entry for kernel higher half mapping
 * 
 * @return Pointer to page directory virtual address. Return NULL if allocation failed
 */
struct PageDirectory* paging_create_new_page_directory(void);

/**
 * Free page directory and delete all page directory entry
 * 
 * @param page_dir Pointer to page directory virtual address
 * @return         True if free operation success 
 */
bool paging_free_page_directory(struct PageDirectory *page_dir);

/**
 * Get currently active page directory virtual address from CR3 register
 * 
 * @note   Assuming page directories lives in kernel memory
 * @return Page directory virtual address currently active (CR3)
 */
struct PageDirectory* paging_get_current_page_directory_addr(void);

/**
 * Change active page directory (indirectly trigger TLB flush for all non-global entry)
 * 
 * @note                        Assuming page directories lives in kernel memory
 * @param page_dir_virtual_addr Page directory virtual address to switch into
 */
void paging_use_page_directory(struct PageDirectory *page_dir_virtual_addr);




#endif