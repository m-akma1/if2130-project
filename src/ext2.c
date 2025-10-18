#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "header/stdlib/string.h"
#include "header/driver/disk.h"
#include "header/filesystem/ext2.h"

const uint8_t fs_signature[BLOCK_SIZE] = {
    'C', 'o', 'u', 'r', 's', 'e', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ',  ' ',
    'D', 'e', 's', 'i', 'g', 'n', 'e', 'd', ' ', 'b', 'y', ' ', ' ', ' ', ' ',  ' ',
    'L', 'a', 'b', ' ', 'S', 'i', 's', 't', 'e', 'r', ' ', 'I', 'T', 'B', ' ',  ' ',
    'M', 'a', 'd', 'e', ' ', 'w', 'i', 't', 'h', ' ', '<', '3', ' ', ' ', ' ',  ' ',
    '-', '-', '-', '-', '-', '-', '-', '-', '-', '-', '-', '2', '0', '2', '5', '\n',
    [BLOCK_SIZE-2] = 'O',
    [BLOCK_SIZE-1] = 'k',
};

/* =================== FILESYSTEM SIGNATURE (fs_signature) =================== */
bool is_empty_storage(void) {
    // Read the first block to check for filesystem signature
    uint8_t signature_block[BLOCK_SIZE];
    read_blocks(signature_block, 0, 1);
    
    // Check if the signature matches our EXT2 filesystem signature
    for (int i = 0; i < 8; i++) {
        if (signature_block[i] != fs_signature[i]) {
            return true; // Empty storage - signature doesn't match
        }
    }
    
    // Check superblock magic number as additional verification
    struct EXT2Superblock superblock;
    read_blocks(&superblock, 1, 1);
    
    return (superblock.s_magic != EXT2_SUPER_MAGIC);
}

/* =================== INODE NUMBER UTILITIES =================== */

uint32_t inode_to_bgd(uint32_t inode){
    uint32_t bgd = (inode - 1) / INODES_PER_GROUP;
    return bgd;
}
// → Converts inode number to EXT2BlockGroupDescriptorTable index

uint32_t inode_to_local(uint32_t inode){
    return (inode - 1) % INODES_PER_GROUP; 
}
// → Converts inode number to local index in EXT2InodeTable.table[]

/* =================== EXT2DirectoryEntry OPERATIONS =================== */

char *get_entry_name(void *entry){
    //strukturnya tuh, [EXT2DirectoryEntry][name][padding], biar ukuran string name tuh bisa berubah ubah, ga statis
    return (char *) entry + sizeof(struct EXT2DirectoryEntry);
}    

struct EXT2DirectoryEntry *get_directory_entry(void *ptr, uint32_t offset){
    return (struct EXT2DirectoryEntry *) ((uint8_t *)ptr +offset);
} 
// → Gets EXT2DirectoryEntry at specific offset in directory block

struct EXT2DirectoryEntry *get_next_directory_entry(struct EXT2DirectoryEntry *entry){
    return (struct EXT2DirectoryEntry *) ((uint8_t *) entry +entry->rec_len);
} 
// → Navigates to next EXT2DirectoryEntry using rec_len

uint16_t get_entry_record_len(uint8_t name_len){
    return (sizeof(struct EXT2DirectoryEntry) + name_len + 3) & ~3;
} 
// → Calculates EXT2DirectoryEntry.rec_len (struct + filename + padding)

// uint32_t get_dir_first_child_offset(void *ptr){
//     return 24;
// } 
// → Finds first non-"." non-".." entry in directory

/* =================== EXT2Inode OPERATIONS =================== */

void sync_node(struct EXT2Inode *node, uint32_t inode){
    // Calculate which block group contains this inode
    uint32_t group = inode_to_bgd(inode);

    // Read the BGD table to get the inode table location
    struct EXT2BlockGroupDescriptorTable bgdt;
    uint8_t bgdt_block[BLOCK_SIZE];
    read_blocks(bgdt_block, 2, 1);
    memcpy(&bgdt, bgdt_block, sizeof(bgdt));

    // Calculate the inode's position within the inode table
    uint32_t local_inode = inode_to_local(inode); // 0-based index in group
    uint32_t inode_table_block = bgdt.table[group].bg_inode_table;
    uint32_t inode_block_offset = local_inode / INODES_PER_TABLE;
    uint32_t inode_index_in_block = local_inode % INODES_PER_TABLE;

    // Read the specific inode table block
    struct EXT2InodeTable inode_table;
    read_blocks(&inode_table, inode_table_block + inode_block_offset, 1);

    // Update the inode in the table
    inode_table.table[inode_index_in_block] = *node;

    // Write the updated inode table block back to disk
    write_blocks(&inode_table, inode_table_block + inode_block_offset, 1);
} 
// → Writes EXT2Inode to correct position in EXT2InodeTable on disk

void init_directory_table(struct EXT2Inode *node, uint32_t inode, uint32_t parent_inode){
    uint8_t dir_buffer[BLOCK_SIZE] = {0};

    struct EXT2DirectoryEntry *self = get_directory_entry(dir_buffer,0);
    self->inode=inode;
    self->file_type=EXT2_FT_DIR;
    self->name_len=1;
    self->rec_len=12;
    char *self_name=get_entry_name(self);
    self_name[0]='.';

    struct EXT2DirectoryEntry *parent = get_next_directory_entry(self);
    parent->inode=parent_inode;
    parent->file_type=EXT2_FT_DIR;
    parent->name_len=2;
    parent->rec_len=12;
    char *parent_name=get_entry_name(parent);
    parent_name[0]='.';
    parent_name[1]='.';

    struct EXT2DirectoryEntry *empty_entry = get_next_directory_entry(parent);
    empty_entry->inode = 0;             
    empty_entry->rec_len = BLOCK_SIZE - 24;  

    node->i_blocks=1;
    node->i_mode=EXT2_S_IFDIR;
    node->i_size=BLOCK_SIZE;
    allocate_node_blocks(dir_buffer,node,inode_to_bgd(inode));
} 
// → Creates "." and ".." entries in new directory

// bool is_directory_empty(uint32_t inode){
//     return 0; //nope
// } 
// → Checks if directory only contains "." and ".." entries

/* =================== BLOCK GROUP DESCRIPTOR & BITMAP OPERATIONS =================== */

uint32_t allocate_node(void){
    struct EXT2BlockGroupDescriptorTable bgdt;
    uint8_t bgdt_block[BLOCK_SIZE];
    read_blocks(bgdt_block, 2, 1);
    memcpy(&bgdt, bgdt_block, sizeof(bgdt));
    int i=0;
    while(bgdt.table[i].bg_free_inodes_count==0){
        i++;
        if(i==GROUPS_COUNT) return 0;
    }
    struct EXT2BlockGroupDescriptor *bgd=&bgdt.table[i];
    uint8_t inode_bitmap[BLOCK_SIZE];
    read_blocks(inode_bitmap, bgd->bg_inode_bitmap, 1);
    int j=0;
    while(inode_bitmap[j]==0xFF){
        j++;
    }
    int k=0;
    uint8_t mask=1;
    while((inode_bitmap[j]&mask)){
        k++;
        mask=mask<<1;
    }
    inode_bitmap[j]|=mask;
    bgd->bg_free_inodes_count--;
    write_blocks(inode_bitmap,bgd->bg_inode_bitmap,1);
    write_blocks(&bgdt, 2, 1);
    uint32_t local_inode = (j * 8) + k;
    uint32_t global_inode = (i * INODES_PER_GROUP) + local_inode + 1;
    return global_inode;
}        
// → Finds free inode in bitmap, returns new inode number

uint32_t allocate_free_block(uint32_t prefered_bgd){
    struct EXT2BlockGroupDescriptorTable bgdt;
    uint8_t bgdt_block[BLOCK_SIZE];
    read_blocks(bgdt_block, 2, 1);
    memcpy(&bgdt, bgdt_block, sizeof(bgdt));

    // Range check for prefered_bgd
    if (prefered_bgd >= GROUPS_COUNT) {
        prefered_bgd = 0;
    }

    int i;
    if(bgdt.table[prefered_bgd].bg_free_blocks_count > 0) {
        i = prefered_bgd;
    } else {
        i = 0;
        while(bgdt.table[i].bg_free_blocks_count == 0){
            i++;
            if(i == GROUPS_COUNT) return 0;
        }
    }

    struct EXT2BlockGroupDescriptor *bgd = &bgdt.table[i];
    uint8_t block_bitmap[BLOCK_SIZE];
    read_blocks(block_bitmap, bgd->bg_block_bitmap, 1);

    int j = 0;
    while(j < BLOCK_SIZE && block_bitmap[j] == 0xFF){
        j++;
    }
    if (j >= BLOCK_SIZE) {
        // No free block found in bitmap
        return 0;
    }

    int k = 0;
    uint8_t mask = 1;
    while((block_bitmap[j] & mask) && k < 8){
        k++;
        mask = mask << 1;
    }
    if (k >= 8) {
        // No free bit found in this byte
        return 0;
    }

    block_bitmap[j] |= mask;
    bgd->bg_free_blocks_count--;

    write_blocks(block_bitmap, bgd->bg_block_bitmap, 1);
    write_blocks(&bgdt, 2, 1);

    // Calculate global block number
    uint32_t local_block = (j * 8) + k;
    uint32_t global_block = (i * BLOCKS_PER_GROUP) + local_block;

    return global_block;
}

void allocate_node_blocks(void *ptr, struct EXT2Inode *node, uint32_t prefered_bgd){
    uint32_t blocks_needed = (node->i_size + BLOCK_SIZE - 1) / BLOCK_SIZE;
    uint32_t blocks_allocated = 0;
    struct EXT2BlockGroupDescriptorTable bgdt;
   uint8_t bgdt_block[BLOCK_SIZE];
    read_blocks(bgdt_block, 2, 1);
    memcpy(&bgdt, bgdt_block, sizeof(bgdt));
    
    // Allocate direct blocks (0-11)
    for (int i = 0; i < 12 && blocks_allocated < blocks_needed; i++) {
        node->i_block[i] = allocate_free_block(prefered_bgd);
        write_blocks((uint8_t*)ptr + (blocks_allocated * BLOCK_SIZE), node->i_block[i], 1);
        blocks_allocated++;
    }
    
    // If more blocks needed, use single indirect (block 12)
    if (blocks_allocated < blocks_needed) {
        // Allocate indirect block
        node->i_block[12] = allocate_free_block(prefered_bgd);
        
        // Create array of block pointers (128 pointers in 512-byte block)
        uint32_t indirect_blocks[BLOCK_SIZE / sizeof(uint32_t)];
        
        // Fill indirect block with data block pointers
        uint32_t indirect_index = 0;
        while (blocks_allocated < blocks_needed && indirect_index < (BLOCK_SIZE / sizeof(uint32_t))) {
            // Allocate data block
            indirect_blocks[indirect_index] = allocate_free_block(prefered_bgd);
            
            // Write data to the allocated block
            write_blocks((uint8_t*)ptr + (blocks_allocated * BLOCK_SIZE), 
                        indirect_blocks[indirect_index], 1);
            
            blocks_allocated++;
            indirect_index++;
        }
        
        // Write the indirect block to disk
        write_blocks(indirect_blocks, node->i_block[12], 1);
    }
    
    // Update blocks count in inode
    node->i_blocks = blocks_allocated;
} 
// → Allocates blocks and populates EXT2Inode.i_block[] array

void deallocate_node(uint32_t inode);    
// → Marks inode as free in bitmap

void deallocate_blocks(void *loc, uint32_t blocks); 
// → Marks blocks as free in bitmap

uint32_t deallocate_block(uint32_t *locations, uint32_t blocks, struct BlockBuffer *bitmap, uint32_t depth, uint32_t *last_bgd, bool bgd_loaded);
// → Handles complex deallocation including indirect blocks

/* =================== FILESYSTEM INITIALIZATION (Multiple Structures) =================== */

void create_ext2(void){
    // 1. Write filesystem signature to block 0
    write_blocks((void*)fs_signature, 0, 1);
    
    // 2. Initialize superblock
    struct EXT2Superblock superblock = {0};
    superblock.s_inodes_count = INODES_PER_GROUP * GROUPS_COUNT;
    superblock.s_blocks_count = DISK_SPACE / BLOCK_SIZE; // Total blocks in filesystem
    superblock.s_r_blocks_count = 0; // Reserved blocks count
    superblock.s_free_blocks_count = superblock.s_blocks_count - (GROUPS_COUNT * 3) - 3; // Minus metadata blocks
    superblock.s_free_inodes_count = (INODES_PER_GROUP * GROUPS_COUNT) - 1; // Minus root inode
    superblock.s_first_data_block = 0;
    superblock.s_first_ino = 2; // First usable inode (inode 1 is reserved for root)
    superblock.s_blocks_per_group = BLOCKS_PER_GROUP;
    superblock.s_frags_per_group = BLOCKS_PER_GROUP;
    superblock.s_inodes_per_group = INODES_PER_GROUP;
    superblock.s_magic = EXT2_SUPER_MAGIC;
    superblock.s_prealloc_blocks = 0;
    superblock.s_prealloc_dir_blocks = 0;
    
    write_blocks(&superblock, 1, 1);
    
    // 3. Create and write block group descriptor table to block 2
    struct EXT2BlockGroupDescriptorTable bgdt = {0};
    
    for (uint32_t i = 0; i < GROUPS_COUNT; i++) {
        // Calculate block positions for each group
        uint32_t group_start = 3 + (i * BLOCKS_PER_GROUP);
        bgdt.table[i].bg_block_bitmap = group_start;
        bgdt.table[i].bg_inode_bitmap = group_start + 1;
        bgdt.table[i].bg_inode_table = group_start + 2;
        bgdt.table[i].bg_free_blocks_count = BLOCKS_PER_GROUP - 3; // Minus metadata blocks
        bgdt.table[i].bg_free_inodes_count = INODES_PER_GROUP;
        bgdt.table[i].bg_used_dirs_count = 0;
    }
    write_blocks(&bgdt, 2, 1);
    
    // 4. Initialize bitmaps for each block group
    for (uint32_t group = 0; group < GROUPS_COUNT; group++) {
        // Initialize block bitmap (all free except metadata blocks)
        uint8_t block_bitmap[BLOCK_SIZE] = {0};
        if (group == 0) {
            // Mark first few blocks as used (signature, superblock, BGD table, bitmaps, inode table)
            block_bitmap[0] = 0x3F; // Binary: 00111111 (blocks 0-5 used)
        }
        write_blocks(block_bitmap, bgdt.table[group].bg_block_bitmap, 1);
        
        // Initialize inode bitmap (all free)
        uint8_t inode_bitmap[BLOCK_SIZE] = {0};
        if (group == 0) {
            // Mark inode 1 as used for root directory
            inode_bitmap[0] = 0x01; // Binary: 00000001 (inode 1 used)
        }
        write_blocks(inode_bitmap, bgdt.table[group].bg_inode_bitmap, 1);
        
        // Initialize inode table (all zeros)
        struct EXT2InodeTable inode_table = {0};
        write_blocks(&inode_table, bgdt.table[group].bg_inode_table, 1);
    }
    
    // 5. Allocate root inode and create root directory
    uint32_t root_inode_num = allocate_node();
    struct EXT2Inode root_inode = {0};
    // Initialize root directory table
    init_directory_table(&root_inode, root_inode_num, root_inode_num); // Root is its own parent

    // 6. Save root inode to inode table
    sync_node(&root_inode, root_inode_num);
}             
// → Creates EXT2Superblock, EXT2BlockGroupDescriptorTable, root directory

void initialize_filesystem_ext2(void){
    if(is_empty_storage()){
        create_ext2(); 
    }
} 
// → Entry point: calls is_empty_storage() then create_ext2() if needed

/* =================== HIGH-LEVEL OPERATIONS (EXT2DriverRequest) =================== */

int8_t read_directory(struct EXT2DriverRequest *prequest); 
// → Lists directory contents using EXT2DirectoryEntry chain

int8_t read(struct EXT2DriverRequest request);  
// → Reads file data using EXT2Inode.i_block[] array

int8_t write(struct EXT2DriverRequest *request); 
// → Creates new file or updates existing file

int8_t delete(struct EXT2DriverRequest request); 
// → Removes file/directory and cleans up all resources

