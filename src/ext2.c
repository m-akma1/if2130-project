#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "header/stdlib/string.h"
#include "header/driver/disk.h"
#include "header/filesystem/ext2.h"
static struct EXT2Superblock superblock;
static struct EXT2BlockGroupDescriptorTable bgd_table;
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

uint32_t get_dir_first_child_offset(void *ptr) {
    struct EXT2DirectoryEntry *dot = (struct EXT2DirectoryEntry *)ptr;
    struct EXT2DirectoryEntry *dotdot = get_next_directory_entry(dot);
    return (uint8_t *)get_next_directory_entry(dotdot) - (uint8_t *)ptr;
}
// → Finds first non-"." non-".." entry in directory

/* =================== EXT2Inode OPERATIONS =================== */

void sync_node(struct EXT2Inode *node, uint32_t inode){
    // Calculate which block group contains this inode
    uint32_t group = inode_to_bgd(inode);

    // Use global block group descriptor table
    struct EXT2BlockGroupDescriptorTable *bgdt = &bgd_table;

    // Calculate the inode's position within the inode table
    uint32_t local_inode = inode_to_local(inode); // 0-based index in group
    uint32_t inode_table_block = bgdt->table[group].bg_inode_table;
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
    sync_node(node,inode);

} 
// → Creates "." and ".." entries in new directory

bool is_directory_empty(uint32_t inode) {
    struct EXT2Inode node;
    uint32_t bgd_idx = inode_to_bgd(inode);
    uint32_t local_idx = inode_to_local(inode);
    
    struct BlockBuffer buf;
    uint32_t inode_block = bgd_table.table[bgd_idx].bg_inode_table + (local_idx / INODES_PER_TABLE);
    uint32_t inode_offset = (local_idx % INODES_PER_TABLE) * INODE_SIZE;
    
    read_blocks(&buf, inode_block, 1);
    memcpy(&node, buf.buf + inode_offset, sizeof(node));
    
    read_blocks(&buf, node.i_block[0], 1);
    uint32_t first_child_offset = get_dir_first_child_offset(buf.buf);
    struct EXT2DirectoryEntry *first_child = get_directory_entry(buf.buf, first_child_offset);
    
    return first_child->inode == 0;
}
// → Checks if directory only contains "." and ".." entries

/* =================== BLOCK GROUP DESCRIPTOR & BITMAP OPERATIONS =================== */

uint32_t allocate_node(void){
    int i=0;
    while(bgd_table.table[i].bg_free_inodes_count==0){
        i++;
        if(i==GROUPS_COUNT) return 0;
    }
    struct EXT2BlockGroupDescriptor *bgd=&bgd_table.table[i];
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
    write_blocks(&bgd_table, 2, 1);
    uint32_t local_inode = (j * 8) + k;
    uint32_t global_inode = (i * INODES_PER_GROUP) + local_inode + 1;
    return global_inode;
}        
// → Finds free inode in bitmap, returns new inode number

uint32_t allocate_free_block(uint32_t prefered_bgd){
    // Range check for prefered_bgd
    if (prefered_bgd >= GROUPS_COUNT) {
        prefered_bgd = 0;
    }

    int i;
    if(bgd_table.table[prefered_bgd].bg_free_blocks_count > 0) {
        i = prefered_bgd;
    } else {
        i = 0;
        while(bgd_table.table[i].bg_free_blocks_count == 0){
            i++;
            if(i == GROUPS_COUNT) return 0;
        }
    }

    struct EXT2BlockGroupDescriptor *bgd = &bgd_table.table[i];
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
    write_blocks(&bgd_table, 2, 1);

    // Calculate global block number
    uint32_t local_block = (j * 8) + k;
    uint32_t global_block = (i * BLOCKS_PER_GROUP) + local_block;

    return global_block;
}

void allocate_node_blocks(void *ptr, struct EXT2Inode *node, uint32_t prefered_bgd){
    uint32_t blocks_needed = (node->i_size + BLOCK_SIZE - 1) / BLOCK_SIZE;
    uint32_t blocks_allocated = 0;
    // Use global bgd_table instead of local bgdt
    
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

void deallocate_node(uint32_t inode) {
    uint32_t bgd_idx = inode_to_bgd(inode);
    uint32_t local_idx = inode_to_local(inode);
    
    struct EXT2Inode node;
    struct BlockBuffer buf;
    uint32_t inode_block = bgd_table.table[bgd_idx].bg_inode_table + (local_idx / INODES_PER_TABLE);
    uint32_t inode_offset = (local_idx % INODES_PER_TABLE) * INODE_SIZE;
    
    read_blocks(&buf, inode_block, 1);
    memcpy(&node, buf.buf + inode_offset, sizeof(node));
    
    deallocate_blocks(node.i_block, node.i_blocks);
    
    memset(&node, 0, sizeof(node));
    memcpy(buf.buf + inode_offset, &node, sizeof(node));
    write_blocks(&buf, inode_block, 1);
    
    struct BlockBuffer bitmap;
    read_blocks(&bitmap, bgd_table.table[bgd_idx].bg_inode_bitmap, 1);
    uint32_t byte_idx = local_idx / 8;
    uint32_t bit_idx = local_idx % 8;
    bitmap.buf[byte_idx] &= ~(1 << bit_idx);
    write_blocks(&bitmap, bgd_table.table[bgd_idx].bg_inode_bitmap, 1);
    
    bgd_table.table[bgd_idx].bg_free_inodes_count++;
    superblock.s_free_inodes_count++;
    
    memcpy(buf.buf, &bgd_table, sizeof(bgd_table));
    write_blocks(&buf, 2, 1);
    
    memcpy(buf.buf, &superblock, sizeof(superblock));
    write_blocks(&buf, 1, 1);
}
// → Marks inode as free in bitmap

uint32_t deallocate_block(uint32_t *locations, uint32_t blocks, struct BlockBuffer *bitmap, 
                         uint32_t depth, uint32_t *last_bgd, bool bgd_loaded) {
    if (depth == 0) {
        for (uint32_t i = 0; i < blocks; i++) {
            if (locations[i] == 0) continue;
            
            uint32_t block_bgd = locations[i] / BLOCKS_PER_GROUP;
            if (!bgd_loaded || block_bgd != *last_bgd) {
                if (bgd_loaded) {
                    write_blocks(bitmap, bgd_table.table[*last_bgd].bg_block_bitmap, 1);
                }
                read_blocks(bitmap, bgd_table.table[block_bgd].bg_block_bitmap, 1);
                *last_bgd = block_bgd;
                bgd_loaded = true;
            }
            
            uint32_t local_block = locations[i] % BLOCKS_PER_GROUP;
            uint32_t byte_idx = local_block / 8;
            uint32_t bit_idx = local_block % 8;
            bitmap->buf[byte_idx] &= ~(1 << bit_idx);
            
            bgd_table.table[block_bgd].bg_free_blocks_count++;
            superblock.s_free_blocks_count++;
        }
        return *last_bgd;
    }
    
    struct BlockBuffer indirect;
    for (uint32_t i = 0; i < blocks; i++) {
        if (locations[i] == 0) continue;
        
        read_blocks(&indirect, locations[i], 1);
        uint32_t *indirect_ptrs = (uint32_t *)indirect.buf;
        uint32_t entries = BLOCK_SIZE / sizeof(uint32_t);
        
        *last_bgd = deallocate_block(indirect_ptrs, entries, bitmap, depth - 1, last_bgd, bgd_loaded);
        bgd_loaded = true;
        
        uint32_t block_bgd = locations[i] / BLOCKS_PER_GROUP;
        if (block_bgd != *last_bgd) {
            write_blocks(bitmap, bgd_table.table[*last_bgd].bg_block_bitmap, 1);
            read_blocks(bitmap, bgd_table.table[block_bgd].bg_block_bitmap, 1);
            *last_bgd = block_bgd;
        }
        
        uint32_t local_block = locations[i] % BLOCKS_PER_GROUP;
        uint32_t byte_idx = local_block / 8;
        uint32_t bit_idx = local_block % 8;
        bitmap->buf[byte_idx] &= ~(1 << bit_idx);
        
        bgd_table.table[block_bgd].bg_free_blocks_count++;
        superblock.s_free_blocks_count++;
    }
    
    return *last_bgd;
}

void deallocate_blocks(void *loc, uint32_t blocks) {
    uint32_t *locations = (uint32_t *)loc;
    struct BlockBuffer bitmap;
    uint32_t last_bgd = 0;
    bool bgd_loaded = false;
    
    uint32_t direct_blocks = blocks < 12 ? blocks : 12;
    if (direct_blocks > 0) {
        last_bgd = deallocate_block(locations, direct_blocks, &bitmap, 0, &last_bgd, bgd_loaded);
        bgd_loaded = true;
    }
    
    if (blocks > 12) {
        last_bgd = deallocate_block(&locations[12], 1, &bitmap, 1, &last_bgd, bgd_loaded);
        bgd_loaded = true;
    }
    
    if (blocks > 12 + BLOCK_SIZE / sizeof(uint32_t)) {
        last_bgd = deallocate_block(&locations[13], 1, &bitmap, 2, &last_bgd, bgd_loaded);
    }
    
    if (bgd_loaded) {
        write_blocks(&bitmap, bgd_table.table[last_bgd].bg_block_bitmap, 1);
    }
    
    struct BlockBuffer buf;
    memcpy(buf.buf, &bgd_table, sizeof(bgd_table));
    write_blocks(&buf, 2, 1);
    
    memcpy(buf.buf, &superblock, sizeof(superblock));
    write_blocks(&buf, 1, 1);
}
/* =================== FILESYSTEM INITIALIZATION (Multiple Structures) =================== */

void create_ext2(void){
    // 1. Write filesystem signature to block 0
    write_blocks((void*)fs_signature, 0, 1);
    
    // 2. Initialize superblock
    memset(&superblock, 0, sizeof(superblock));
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
    memset(&bgd_table, 0, sizeof(bgd_table));
    for (uint32_t i = 0; i < GROUPS_COUNT; i++) {
        // Calculate block positions for each group
        uint32_t group_start = 3 + (i * BLOCKS_PER_GROUP);
        bgd_table.table[i].bg_block_bitmap = group_start;
        bgd_table.table[i].bg_inode_bitmap = group_start + 1;
        bgd_table.table[i].bg_inode_table = group_start + 2;
        bgd_table.table[i].bg_free_blocks_count = BLOCKS_PER_GROUP - 3; // Minus metadata blocks
        bgd_table.table[i].bg_free_inodes_count = INODES_PER_GROUP;
        bgd_table.table[i].bg_used_dirs_count = 0;
    }
    write_blocks(&bgd_table, 2, 1);
    
    // 4. Initialize bitmaps for each block group
    for (uint32_t group = 0; group < GROUPS_COUNT; group++) {
        // Initialize block bitmap (all free except metadata blocks)
        uint8_t block_bitmap[BLOCK_SIZE] = {0};
        if (group == 0) {
            // Mark first few blocks as used (signature, superblock, BGD table, bitmaps, inode table)
            block_bitmap[0] = 0x3F; // Binary: 00111111 (blocks 0-5 used)
        }
    write_blocks(block_bitmap, bgd_table.table[group].bg_block_bitmap, 1);
        
        // Initialize inode bitmap (all free)
        uint8_t inode_bitmap[BLOCK_SIZE] = {0};

    write_blocks(inode_bitmap, bgd_table.table[group].bg_inode_bitmap, 1);
        
        // Initialize inode table (all zeros)
        struct EXT2InodeTable inode_table = {0};
    write_blocks(&inode_table, bgd_table.table[group].bg_inode_table, 1);
    }
    
    // 5. Allocate root inode and create root directory
    uint32_t root_inode_num = allocate_node();
    struct EXT2Inode root_inode = {0};
    // Initialize root directory table
    init_directory_table(&root_inode, root_inode_num, root_inode_num); // Root is its own parent
}             
// → Creates EXT2Superblock, EXT2BlockGroupDescriptorTable, root directory

void initialize_filesystem_ext2(void) {
    if (is_empty_storage()) {
        create_ext2();
    } else {
        struct BlockBuffer buf;
        read_blocks(&buf, 1, 1);
        memcpy(&superblock, buf.buf, sizeof(superblock));
        
        read_blocks(&buf, 2, 1);
        memcpy(&bgd_table, buf.buf, sizeof(bgd_table));
    }
}
// → Entry point: calls is_empty_storage() then create_ext2() if needed

/* =================== HIGH-LEVEL OPERATIONS (EXT2DriverRequest) =================== */

int8_t read_directory(struct EXT2DriverRequest *prequest) {
    uint32_t bgd_idx = inode_to_bgd(prequest->parent_inode);
    uint32_t local_idx = inode_to_local(prequest->parent_inode);
    
    if (bgd_idx >= GROUPS_COUNT) return 3;
    
    struct EXT2Inode node;
    struct BlockBuffer buf;
    uint32_t inode_block = bgd_table.table[bgd_idx].bg_inode_table + (local_idx / INODES_PER_TABLE);
    uint32_t inode_offset = (local_idx % INODES_PER_TABLE) * INODE_SIZE;
    
    read_blocks(&buf, inode_block, 1);
    memcpy(&node, buf.buf + inode_offset, sizeof(node));
    
    if (!(node.i_mode & EXT2_S_IFDIR)) return 1;
    
    read_blocks(&buf, node.i_block[0], 1);
    memcpy(prequest->buf, buf.buf, BLOCK_SIZE);
    
    return 0;
}

int8_t read(struct EXT2DriverRequest request){ 
    // 1. Load block group descriptor table
    struct EXT2BlockGroupDescriptorTable *bgdt = &bgd_table;

    // 2. Locate parent inode
    uint32_t parent_group = inode_to_bgd(request.parent_inode);
    uint32_t parent_local = inode_to_local(request.parent_inode);
    if (parent_group >= GROUPS_COUNT) {
        return 4; // Parent folder invalid
    }
    uint32_t parent_table_block = bgdt->table[parent_group].bg_inode_table + (parent_local / INODES_PER_TABLE);
    struct EXT2InodeTable inode_table;
    read_blocks(&inode_table, parent_table_block, 1);
    struct EXT2Inode *parent_inode = &inode_table.table[parent_local % INODES_PER_TABLE];
    if (!(parent_inode->i_mode & EXT2_S_IFDIR)) {
        return 4; // Parent folder invalid
    }
    if (parent_inode->i_block[0] == 0) return -1;

    // 3. Read the first data block of the parent directory
    uint8_t dir_block[BLOCK_SIZE];
    read_blocks(dir_block, parent_inode->i_block[0], 1);

    // 4. Search directory entries for the requested name
    struct EXT2DirectoryEntry *entry = get_directory_entry(dir_block, 0);
    char *name = get_entry_name(entry);
    uint32_t offset = 0;
    int found = 0;
    while (offset < BLOCK_SIZE && entry->inode != 0) {
        if (entry->name_len == request.name_len &&
            memcmp(name, request.name, entry->name_len) == 0) {
            found = 1;
            break;
        }
        offset += entry->rec_len;
        entry = get_next_directory_entry(entry);
        name = get_entry_name(entry);
    }
    if (!found) {
        return 3; // Not found
    }

    // 5. Load the file inode
    uint32_t file_inode_num = entry->inode;
    uint32_t file_group = inode_to_bgd(file_inode_num);
    uint32_t file_local = inode_to_local(file_inode_num);
    if (file_group >= GROUPS_COUNT) {
        return 3; // Not found
    }
    uint32_t file_table_block = bgdt->table[file_group].bg_inode_table + (file_local / INODES_PER_TABLE);
    read_blocks(&inode_table, file_table_block, 1);
    struct EXT2Inode *file_inode = &inode_table.table[file_local % INODES_PER_TABLE];

    // Check if it's a regular file
    if (!(file_inode->i_mode & EXT2_S_IFREG)) {
        return 1; // Not a file
    }

    // 6. Read file data: direct and indirect blocks
    uint32_t bytes_read = 0;
    uint32_t file_size = file_inode->i_size;
    if (request.buffer_size < file_size) {
        return 2; // Not enough buffer
    }
    uint32_t to_read = file_size;

    // Read direct blocks
    for (int i = 0; i < 12 && bytes_read < to_read; i++) {
        if (file_inode->i_block[i] == 0) break;
        read_blocks((uint8_t*)request.buf + bytes_read, file_inode->i_block[i], 1);
        bytes_read += BLOCK_SIZE;
    }

    // Read single indirect blocks if needed
    if (bytes_read < to_read && file_inode->i_block[12] != 0) {
        uint32_t indirect_blocks[BLOCK_SIZE / sizeof(uint32_t)];
        read_blocks(indirect_blocks, file_inode->i_block[12], 1);
        int indirect_count = (to_read - bytes_read + BLOCK_SIZE - 1) / BLOCK_SIZE;
        for (int j = 0; j < indirect_count && bytes_read < to_read; j++) {
            if (indirect_blocks[j] == 0) break;
            read_blocks((uint8_t*)request.buf + bytes_read, indirect_blocks[j], 1);
            bytes_read += BLOCK_SIZE;
        }
    }

    // Read double indirect blocks if needed
    if (bytes_read < to_read && file_inode->i_block[13] != 0) {
        uint32_t double_indirect_blocks[BLOCK_SIZE / sizeof(uint32_t)];
        read_blocks(double_indirect_blocks, file_inode->i_block[13], 1);
        int double_indirect_count = BLOCK_SIZE / sizeof(uint32_t);
        for (int i = 0; i < double_indirect_count && bytes_read < to_read; i++) {
            if (double_indirect_blocks[i] == 0) continue;
            uint32_t indirect_blocks[BLOCK_SIZE / sizeof(uint32_t)];
            read_blocks(indirect_blocks, double_indirect_blocks[i], 1);
            int indirect_count = BLOCK_SIZE / sizeof(uint32_t);
            for (int j = 0; j < indirect_count && bytes_read < to_read; j++) {
                if (indirect_blocks[j] == 0) continue;
                read_blocks((uint8_t*)request.buf + bytes_read, indirect_blocks[j], 1);
                bytes_read += BLOCK_SIZE;
            }
        }
    }
    return 0;
}  
// → Reads file data using EXT2Inode.i_block[] array

int8_t write(struct EXT2DriverRequest *request){

    // 1. Use global block group descriptor table
    struct EXT2BlockGroupDescriptorTable *bgdt = &bgd_table;

    // 2. Locate parent inode
    uint32_t parent_group = inode_to_bgd(request->parent_inode);
    uint32_t parent_local = inode_to_local(request->parent_inode);
    uint32_t parent_table_block = bgdt->table[parent_group].bg_inode_table + (parent_local / INODES_PER_TABLE);
    struct EXT2InodeTable inode_table;
    read_blocks(&inode_table, parent_table_block, 1);
    struct EXT2Inode *parent_inode = &inode_table.table[parent_local % INODES_PER_TABLE];

    // 3. Read the first data block of the parent directory
    uint8_t dir_block[BLOCK_SIZE];
    read_blocks(dir_block, parent_inode->i_block[0], 1);

    // 4. Search directory entries for the requested name
    struct EXT2DirectoryEntry *entry = get_directory_entry(dir_block, 0);
    char *name=get_entry_name(entry);
    uint32_t offset = 0;
    int found = 0;
    while (offset < BLOCK_SIZE && entry->inode != 0) {
        if (entry->name_len == request->name_len &&
            memcmp(name, request->name, entry->name_len) == 0) {
            found = 1;
            break;
        }
        offset += entry->rec_len;
        entry = get_next_directory_entry(entry);
        name=get_entry_name(entry);
    }

    uint32_t file_inode_num;
    struct EXT2Inode file_inode = {0};
    int is_new_file = 0;

    if (found) {
        // File exists: load its inode
        file_inode_num = entry->inode;
        uint32_t file_group = inode_to_bgd(file_inode_num);
        uint32_t file_local = inode_to_local(file_inode_num);
    uint32_t file_table_block = bgdt->table[file_group].bg_inode_table + (file_local / INODES_PER_TABLE);
        read_blocks(&inode_table, file_table_block, 1);
        file_inode = inode_table.table[file_local % INODES_PER_TABLE];
    } else {
        // File does not exist: allocate inode and directory entry
        file_inode_num = allocate_node();
        is_new_file = 1;
                entry->inode = file_inode_num;
                entry->file_type = EXT2_FT_REG_FILE;
                entry->name_len = request->name_len;
                entry->rec_len = get_entry_record_len(entry->name_len);
                memcpy(get_entry_name(entry), request->name, request->name_len);
                // Write updated directory block
                write_blocks(dir_block, parent_inode->i_block[0], 1);
                file_inode.i_size=request->buffer_size;
                file_inode.i_mode=EXT2_FT_REG_FILE;
         
        
    }

    // 5. Deallocate old blocks if overwriting
    uint32_t bytes_written = 0;
    uint32_t to_write = request->buffer_size;
    if (!is_new_file) {
        deallocate_blocks(file_inode.i_block, file_inode.i_blocks);
        memset(file_inode.i_block, 0, sizeof(file_inode.i_block));
    }

    // Allocate new blocks and write data using allocate_node_blocks
    file_inode.i_size = to_write;
    allocate_node_blocks(request->buf, &file_inode, inode_to_bgd(file_inode_num));

    // Update inode size and block count
    file_inode.i_size = to_write;
    file_inode.i_blocks = (to_write + BLOCK_SIZE - 1) / BLOCK_SIZE;
    file_inode.i_mode = EXT2_S_IFREG;

    // Save file inode
    uint32_t file_group = inode_to_bgd(file_inode_num);
    uint32_t file_local = inode_to_local(file_inode_num);
    uint32_t file_table_block = bgdt->table[file_group].bg_inode_table + (file_local / INODES_PER_TABLE);
    read_blocks(&inode_table, file_table_block, 1);
    inode_table.table[file_local % INODES_PER_TABLE] = file_inode;
    write_blocks(&inode_table, file_table_block, 1);

    return 0;
} 
// → Creates new file or updates existing file

int8_t delete(struct EXT2DriverRequest request); 
// → Removes file/directory and cleans up all resources

