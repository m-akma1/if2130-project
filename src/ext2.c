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
    sync_node(node,inode);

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

void deallocate_node(uint32_t inode) {
    uint32_t group = inode_to_bgd(inode);
    struct EXT2BlockGroupDescriptorTable bgdt;
    uint8_t bgdt_block[BLOCK_SIZE];
    read_blocks(bgdt_block, 2, 1);
    memcpy(&bgdt, bgdt_block, sizeof(bgdt));
    struct EXT2BlockGroupDescriptor *bgd = &bgdt.table[group];

    uint8_t inode_bitmap[BLOCK_SIZE];
    read_blocks(inode_bitmap, bgd->bg_inode_bitmap, 1);

    uint32_t local_inode = inode_to_local(inode);
    uint32_t byte_index = local_inode / 8;
    uint8_t bit_mask = 1 << (local_inode % 8);

    inode_bitmap[byte_index] &= ~bit_mask;
    bgd->bg_free_inodes_count++;

    write_blocks(inode_bitmap, bgd->bg_inode_bitmap, 1);
    write_blocks(&bgdt, 2, 1);
}   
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

int8_t read(struct EXT2DriverRequest request){
    // 1. Load block group descriptor table
    struct EXT2BlockGroupDescriptorTable bgdt;
    uint8_t bgdt_block[BLOCK_SIZE];
    read_blocks(bgdt_block, 2, 1);
    memcpy(&bgdt, bgdt_block, sizeof(bgdt));

    // 2. Locate parent inode
    uint32_t parent_group = inode_to_bgd(request.parent_inode);
    uint32_t parent_local = inode_to_local(request.parent_inode);
    uint32_t parent_table_block = bgdt.table[parent_group].bg_inode_table + (parent_local / INODES_PER_TABLE);
    struct EXT2InodeTable inode_table;
    read_blocks(&inode_table, parent_table_block, 1);
    struct EXT2Inode *parent_inode = &inode_table.table[parent_local % INODES_PER_TABLE];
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
        return -1; // Not found
    }

    // 5. Load the file inode
    uint32_t file_inode_num = entry->inode;
    uint32_t file_group = inode_to_bgd(file_inode_num);
    uint32_t file_local = inode_to_local(file_inode_num);
    uint32_t file_table_block = bgdt.table[file_group].bg_inode_table + (file_local / INODES_PER_TABLE);
    read_blocks(&inode_table, file_table_block, 1);
    struct EXT2Inode *file_inode = &inode_table.table[file_local % INODES_PER_TABLE];

    // 6. Read file data: direct and single indirect blocks
    uint32_t bytes_read = 0;
    uint32_t file_size = file_inode->i_size;
    uint32_t to_read = request.buffer_size < file_size ? request.buffer_size : file_size;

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
    return 0;
}  
// → Reads file data using EXT2Inode.i_block[] array

int8_t write(struct EXT2DriverRequest *request){

    // 1. Load block group descriptor table
    struct EXT2BlockGroupDescriptorTable bgdt;
    uint8_t bgdt_block[BLOCK_SIZE];
    read_blocks(bgdt_block, 2, 1);
    memcpy(&bgdt, bgdt_block, sizeof(bgdt));

    // 2. Locate parent inode
    uint32_t parent_group = inode_to_bgd(request->parent_inode);
    uint32_t parent_local = inode_to_local(request->parent_inode);
    uint32_t parent_table_block = bgdt.table[parent_group].bg_inode_table + (parent_local / INODES_PER_TABLE);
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
        uint32_t file_table_block = bgdt.table[file_group].bg_inode_table + (file_local / INODES_PER_TABLE);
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

    // 5. Write file data (direct and single indirect blocks)
    uint32_t bytes_written = 0;
    uint32_t to_write = request->buffer_size;
    // Free old blocks if overwriting (not implemented here for simplicity)

    // Write direct blocks
    for (int i = 0; i < 12 && bytes_written < to_write; i++) {

        if (!is_new_file && file_inode.i_block[i] != 0) {
            if(request->buffer_size < BLOCK_SIZE){
                uint8_t temp[BLOCK_SIZE]={0};
                memcpy(temp,(uint8_t*) request->buf,request->buffer_size);
                write_blocks(temp, file_inode.i_block[i], 1);
             } else{
                write_blocks((uint8_t*)request->buf + bytes_written, file_inode.i_block[i], 1);
            }
        } else {
            uint32_t blk = allocate_free_block(inode_to_bgd(file_inode_num));
            file_inode.i_block[i] = blk;
            if(request->buffer_size < BLOCK_SIZE){
                uint8_t temp[BLOCK_SIZE]={0};
                memcpy(temp,(uint8_t*) request->buf,request->buffer_size);
                write_blocks(temp, blk, 1);
            } else{            
            write_blocks((uint8_t*)request->buf + bytes_written, blk, 1);
            }
            
        }
        bytes_written += BLOCK_SIZE;
    }

    // Write single indirect blocks if needed
    if (bytes_written < to_write) {
        uint32_t indirect_blocks[BLOCK_SIZE / sizeof(uint32_t)] = {0};
        if (!is_new_file && file_inode.i_block[12] != 0) {
            read_blocks(indirect_blocks, file_inode.i_block[12], 1);
        } else {
            uint32_t blk = allocate_free_block(inode_to_bgd(file_inode_num));
            if (blk == 0) return -1; // Allocation failed, prevent writing to block 0
            file_inode.i_block[12] = blk;
        }
        int indirect_count = (to_write - bytes_written + BLOCK_SIZE - 1) / BLOCK_SIZE;
        for (int j = 0; j < indirect_count && bytes_written < to_write; j++) {
            if (!is_new_file && indirect_blocks[j] != 0) {
                write_blocks((uint8_t*)request->buf + bytes_written, indirect_blocks[j], 1);
            } else {
                uint32_t blk = allocate_free_block(inode_to_bgd(file_inode_num));
                if (blk == 0) return -1; // Allocation failed, prevent writing to block 0
                indirect_blocks[j] = blk;
                write_blocks((uint8_t*)request->buf + bytes_written, blk, 1);
            }
            bytes_written += BLOCK_SIZE;
        }
        write_blocks(indirect_blocks, file_inode.i_block[12], 1);
    }

    // Update inode size and block count
    file_inode.i_size = to_write;
    file_inode.i_blocks = (to_write + BLOCK_SIZE - 1) / BLOCK_SIZE;
    file_inode.i_mode = EXT2_S_IFREG;

    // Save file inode
    uint32_t file_group = inode_to_bgd(file_inode_num);
    uint32_t file_local = inode_to_local(file_inode_num);
    uint32_t file_table_block = bgdt.table[file_group].bg_inode_table + (file_local / INODES_PER_TABLE);
    read_blocks(&inode_table, file_table_block, 1);
    inode_table.table[file_local % INODES_PER_TABLE] = file_inode;
    write_blocks(&inode_table, file_table_block, 1);

    return 0;
} 
// → Creates new file or updates existing file

int8_t delete(struct EXT2DriverRequest request); 
// → Removes file/directory and cleans up all resources

