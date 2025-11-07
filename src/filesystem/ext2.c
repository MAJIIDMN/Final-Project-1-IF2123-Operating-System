#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "header/stdlib/string.h"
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

static struct EXT2Superblock superblock_state;
static struct EXT2BlockGroupDescriptorTable bgdt_state;

// Forward declarations
uint32_t allocate_single_block(uint32_t preferred_bgd);

/**
 *  REGULAR function
 */

/**
 * get the name of the entry
 * @param entry the directory entry
 * @return the name of the entry
 */
char *get_entry_name(void *entry) {
    struct EXT2DirectoryEntry *e = (struct EXT2DirectoryEntry *)entry;
    static char buffer[256];
    uint16_t len = e->name_len; /* header defines this as uint16_t */
    if(len >= sizeof(buffer)) len = sizeof(buffer) - 1;
    uint8_t *name_src = (uint8_t *)entry + sizeof(struct EXT2DirectoryEntry);
    for (uint16_t i = 0; i < len; i++) buffer[i] = name_src[i];
    buffer[len] = '\0';
    return buffer;
}

/**
 * get the directory entry from the buffer
 * @param ptr the buffer that contains the directory table
 * @param offset the offset of the entry 
 * @return the directory entry
 */
struct EXT2DirectoryEntry *get_directory_entry(void *ptr, uint32_t offset){
    if(!ptr){
        return NULL;
    }
    return (struct EXT2DirectoryEntry *)((uint8_t *)ptr + offset);
}

/**
 * get the next directory entry from the current entry
 * @param entry the current entry
 * @return the next directory entry
 */
struct EXT2DirectoryEntry *get_next_directory_entry(struct EXT2DirectoryEntry *entry){
    if(!entry){
        return NULL;
    }
    if(entry->rec_len == 0){
        return NULL;
    }
    return (struct EXT2DirectoryEntry *)((uint8_t *)entry + entry->rec_len);
}

/**
 * get the record length of the entry
 * @param name_len the length of the name of the entry
 * @return the record length of the entry
 */
uint16_t get_entry_record_len(uint8_t name_len){
    uint16_t len = (uint16_t)(sizeof(struct EXT2DirectoryEntry) + name_len);
    if(len % 4){
        len += (4-(len%4));
    }
    return len;
}

/**
 * get the offset of the first child of the directory
 * @param ptr the buffer that contains the directory table
 * @return the offset of the first child of the directory
 */
uint32_t get_dir_first_child_offset(void *ptr){
    if(!ptr) return 0;
    uint32_t offset = 0;
    while (offset < BLOCK_SIZE) {
        struct EXT2DirectoryEntry *e = get_directory_entry(ptr, offset);
        if(!e) break;
        if(e->inode != 0) {
            char *name = get_entry_name(e);
            if(!(name[0] == '.' && name[1] == '\0') &&
                !(name[0] == '.' && name[1] == '.' && name[2] == '\0')) {
                return offset;
            }
        }
        if(e->rec_len == 0) break;
        offset += e->rec_len;
    }
    return 0;
}


/* =================== MAIN FUNCTION OF EXT32 FILESYSTEM ============================*/

/**
 * @brief get bgd index from inode, inode will starts at index 1
 * @param inode 1 to INODES_PER_GROUP * GROUP_COUNT
 * @return bgd index (0 to GROUP_COUNT - 1)
 */
uint32_t inode_to_bgd(uint32_t inode) {
    return (inode - 1) / INODES_PER_GROUP;
}

/**
 * @brief get inode local index in the corrresponding bgd
 * @param inode 1 to INODES_PER_GROUP * GROUP_COUNT
 * @return local index
 */
uint32_t inode_to_local(uint32_t inode) {
    return (inode - 1) % INODES_PER_GROUP;
}

/**
 * @brief create a new directory using given node
 * first item of directory table is its node location (name will be .)
 * second item of directory is its parent location (name will be ..)
 * @param node pointer of inode
 * @param inode inode that already allocated
 * @param parent_inode inode of parent directory (if root directory, the parent is itself)
 */
void init_directory_table(struct EXT2Inode *node, uint32_t inode, uint32_t parent_inode) {
    struct BlockBuffer buffer;
    memset(buffer.buf, 0, BLOCK_SIZE);
    
    uint32_t offset = 0;
    
    // Create "." entry
    struct EXT2DirectoryEntry dot;
    dot.inode = inode;
    dot.name_len = 1;
    dot.file_type = EXT2_FT_DIR;
    dot.rec_len = get_entry_record_len(dot.name_len);
    memcpy(buffer.buf + offset, &dot, sizeof(dot));
    memcpy(buffer.buf + offset + sizeof(dot), ".", 1);
    offset += dot.rec_len;
    
    // Create ".." entry
    struct EXT2DirectoryEntry dotdot;
    dotdot.inode = parent_inode;
    dotdot.name_len = 2;
    dotdot.file_type = EXT2_FT_DIR;
    dotdot.rec_len = (uint16_t)(BLOCK_SIZE - offset);
    memcpy(buffer.buf + offset, &dotdot, sizeof(dotdot));
    memcpy(buffer.buf + offset + sizeof(dotdot), "..", 2);
    
    write_blocks(&buffer, node->i_block[0], 1);
}
/**
 * @brief check whether filesystem signature is missing or not in boot sector
 *
 * @return true if memcmp(boot_sector, fs_signature) returning inequality
 */
bool is_empty_storage(void){
    struct BlockBuffer buffer;
    read_blocks(&buffer, 0, 1);
    return memcmp(buffer.buf, fs_signature, BLOCK_SIZE) != 0;
}

/**
 * @brief create a new EXT2 filesystem. Will write fs_signature into boot sector,
 * initialize super block, bgd table, block and inode bitmap, and create root directory
 */
void create_ext2(void){
    struct BlockBuffer buffer;

    memset(buffer.buf, 0, BLOCK_SIZE);
    memcpy(buffer.buf, fs_signature, BLOCK_SIZE);
    write_blocks(&buffer, 0, 1);

    memset(&superblock_state, 0, sizeof(superblock_state));
    uint32_t total_blocks = DISK_SPACE / BLOCK_SIZE;
    superblock_state.s_blocks_count = total_blocks;
    superblock_state.s_inodes_count = INODES_PER_GROUP * GROUPS_COUNT;
    superblock_state.s_r_blocks_count = 0;
    
    superblock_state.s_free_blocks_count = (total_blocks > 3) ? (total_blocks - 3) : 0;
    superblock_state.s_free_inodes_count = superblock_state.s_inodes_count - 1;
    superblock_state.s_first_data_block = 1;
    superblock_state.s_first_ino = 1;
    superblock_state.s_blocks_per_group = BLOCKS_PER_GROUP;
    superblock_state.s_frags_per_group = 0;
    superblock_state.s_inodes_per_group = INODES_PER_GROUP;
    superblock_state.s_magic = EXT2_SUPER_MAGIC;
    superblock_state.s_prealloc_blocks = 0;
    superblock_state.s_prealloc_dir_blocks = 0;

    memset(buffer.buf, 0, BLOCK_SIZE);
    memcpy(buffer.buf, &superblock_state, sizeof(superblock_state));
    write_blocks(&buffer, 1, 1);

    memset(&bgdt_state, 0, sizeof(bgdt_state));
    uint32_t meta_block = 3;
    if(GROUPS_COUNT > 0) {
        /* group 0 */
        bgdt_state.table[0].bg_block_bitmap = meta_block++;
        bgdt_state.table[0].bg_inode_bitmap  = meta_block++;
        bgdt_state.table[0].bg_inode_table   = meta_block;
        meta_block += INODES_TABLE_BLOCK_COUNT;
        bgdt_state.table[0].bg_free_blocks_count = (uint16_t)(BLOCKS_PER_GROUP - (3 + INODES_TABLE_BLOCK_COUNT)); /* rough */
        bgdt_state.table[0].bg_free_inodes_count = (uint16_t)(INODES_PER_GROUP - 1); /* reserve inode 1 */
        bgdt_state.table[0].bg_used_dirs_count = 1; /* root directory */
    }

    memset(buffer.buf, 0, BLOCK_SIZE);
    memcpy(buffer.buf, &bgdt_state, sizeof(bgdt_state));
    write_blocks(&buffer, 2, 1);

    if(GROUPS_COUNT > 0) {
        memset(buffer.buf, 0, BLOCK_SIZE);
        
        for (uint32_t b = 0; b <= 2; b++) {
            uint32_t bit = b % BLOCKS_PER_GROUP;
            buffer.buf[bit / 8] |= (uint8_t)(1U << (bit % 8));
        }
        
        uint32_t start_meta = bgdt_state.table[0].bg_block_bitmap;
        uint32_t end_meta_exclusive = bgdt_state.table[0].bg_inode_table + INODES_TABLE_BLOCK_COUNT;
        for (uint32_t b = start_meta; b < end_meta_exclusive; b++) {
            uint32_t bit = b % BLOCKS_PER_GROUP;
            buffer.buf[bit / 8] |= (uint8_t)(1U << (bit % 8));
        }

        uint32_t root_data_block = end_meta_exclusive;
        if(root_data_block < total_blocks) {
            uint32_t bit = root_data_block % BLOCKS_PER_GROUP;
            buffer.buf[bit / 8] |= (uint8_t)(1U << (bit % 8));
        }

        write_blocks(&buffer, bgdt_state.table[0].bg_block_bitmap, 1);

        memset(buffer.buf, 0, BLOCK_SIZE);
        buffer.buf[0] |= 0x01;
        write_blocks(&buffer, bgdt_state.table[0].bg_inode_bitmap, 1);

        memset(buffer.buf, 0, BLOCK_SIZE);
        for (uint32_t i = 0; i < INODES_TABLE_BLOCK_COUNT; i++) {
            write_blocks(&buffer, bgdt_state.table[0].bg_inode_table + i, 1);
        }

        struct EXT2Inode root_inode;
        memset(&root_inode, 0, sizeof(root_inode));
        root_inode.i_mode = EXT2_S_IFDIR;
        root_inode.i_size = BLOCK_SIZE;
        root_inode.i_blocks = 1;
        root_inode.i_block[0] = root_data_block;

        memset(buffer.buf, 0, BLOCK_SIZE);
        memcpy(buffer.buf, &root_inode, sizeof(root_inode));
        write_blocks(&buffer, bgdt_state.table[0].bg_inode_table, 1);

        memset(buffer.buf, 0, BLOCK_SIZE);
        uint32_t offset = 0;

        struct EXT2DirectoryEntry dot;
        dot.inode = 1;
        dot.name_len = 1;
        dot.file_type = EXT2_FT_DIR;
        dot.rec_len = get_entry_record_len(dot.name_len);
        memcpy(buffer.buf + offset, &dot, sizeof(dot));
        memcpy(buffer.buf + offset + sizeof(dot), ".", 1);
        offset += dot.rec_len;

        struct EXT2DirectoryEntry dotdot;
        dotdot.inode = 1;
        dotdot.name_len = 2;
        dotdot.file_type = EXT2_FT_DIR;
        dotdot.rec_len = (uint16_t)(BLOCK_SIZE - offset);
        memcpy(buffer.buf + offset, &dotdot, sizeof(dotdot));
        memcpy(buffer.buf + offset + sizeof(dotdot), "..", 2);

        write_blocks(&buffer, root_data_block, 1);
    }

    memset(buffer.buf, 0, BLOCK_SIZE);
    memcpy(buffer.buf, &superblock_state, sizeof(superblock_state));
    write_blocks(&buffer, 1, 1);

    memset(buffer.buf, 0, BLOCK_SIZE);
    memcpy(buffer.buf, &bgdt_state, sizeof(bgdt_state));
    write_blocks(&buffer, 2, 1);
}

/**
 * @brief Initialize file system driver state, if is_empty_storage() then create_ext2()
 * Else, read and cache super block (located at block 1) and bgd table (located at block 2) into state
 */
void initialize_filesystem_ext2(void){
    struct BlockBuffer buffer;

    if(is_empty_storage()) {
        create_ext2();
        return;
    }

    read_blocks(&buffer, 1, 1);
    memset(&superblock_state, 0, sizeof(superblock_state));
    memcpy(&superblock_state, buffer.buf, sizeof(superblock_state));

    read_blocks(&buffer, 2, 1);
    memset(&bgdt_state, 0, sizeof(bgdt_state));
    memcpy(&bgdt_state, buffer.buf, sizeof(bgdt_state));
}

/**
 * @brief check whether a directory table has children or not
 * @param inode of a directory table
 * @return true if first_child_entry->inode = 0
 */
bool is_directory_empty(uint32_t inode) {
    struct BlockBuffer buffer;
    uint32_t bgd_index = inode_to_bgd(inode);
    uint32_t local_inode = inode_to_local(inode);
    
    // Read the inode
    read_blocks(&buffer, bgdt_state.table[bgd_index].bg_inode_table + (local_inode * INODE_SIZE) / BLOCK_SIZE, 1);
    struct EXT2Inode *node = (struct EXT2Inode *)(buffer.buf + (local_inode * INODE_SIZE) % BLOCK_SIZE);
    
    // Check if it's a directory
    if (!(node->i_mode & EXT2_S_IFDIR)) {
        return false;
    }
    
    // Read the directory data block
    if (node->i_blocks == 0 || node->i_block[0] == 0) {
        return true; // Empty directory
    }
    
    read_blocks(&buffer, node->i_block[0], 1);
    
    // Find first child (skip "." and ".." entries)
    uint32_t first_child_offset = get_dir_first_child_offset(buffer.buf);
    return first_child_offset == 0; // No children found
}



/* =============================== CRUD FUNC ======================================== */

/**
 * @brief EXT2 Folder / Directory read
 * @param request buf point to struct EXT2 Directory
 * @return Error code: 0 success - 1 not a folder - 2 not found - 3 parent folder invalid - -1 unknown
 */
int8_t read_directory(struct EXT2DriverRequest *prequest) {
    if (!prequest || !prequest->buf || !prequest->name) {
        return -1; // Invalid parameters
    }
    
    // Validate parent inode
    if (prequest->parent_inode == 0 || prequest->parent_inode > superblock_state.s_inodes_count) {
        return 3; // Parent folder invalid
    }
    
    struct BlockBuffer buffer;
    uint32_t parent_bgd = inode_to_bgd(prequest->parent_inode);
    uint32_t parent_local = inode_to_local(prequest->parent_inode);
    
    // Read parent inode
    read_blocks(&buffer, bgdt_state.table[parent_bgd].bg_inode_table + (parent_local * INODE_SIZE) / BLOCK_SIZE, 1);
    struct EXT2Inode *parent_node = (struct EXT2Inode *)(buffer.buf + (parent_local * INODE_SIZE) % BLOCK_SIZE);
    
    // Check if parent is a directory
    if (!(parent_node->i_mode & EXT2_S_IFDIR)) {
        return 3; // Parent folder invalid
    }
    
    // Read parent directory data
    if (parent_node->i_blocks == 0 || parent_node->i_block[0] == 0) {
        return 2; // Not found
    }
    
    read_blocks(&buffer, parent_node->i_block[0], 1);
    
    // Search for the directory entry
    uint32_t offset = 0;
    while (offset < BLOCK_SIZE) {
        struct EXT2DirectoryEntry *entry = get_directory_entry(buffer.buf, offset);
        if (!entry || entry->rec_len == 0) break;
        
        if (entry->inode != 0) {
            char *entry_name = get_entry_name(entry);
            if (entry_name && memcmp(entry_name, prequest->name, prequest->name_len) == 0 && 
                entry_name[prequest->name_len] == '\0') {
                
                // Check if it's a directory
                if (entry->file_type != EXT2_FT_DIR) {
                    return 1; // Not a folder
                }
                
                // Found the directory, read its inode
                uint32_t target_bgd = inode_to_bgd(entry->inode);
                uint32_t target_local = inode_to_local(entry->inode);
                
                read_blocks(&buffer, bgdt_state.table[target_bgd].bg_inode_table + (target_local * INODE_SIZE) / BLOCK_SIZE, 1);
                struct EXT2Inode *target_node = (struct EXT2Inode *)(buffer.buf + (target_local * INODE_SIZE) % BLOCK_SIZE);
                
                // Read directory content
                if (target_node->i_blocks > 0 && target_node->i_block[0] != 0) {
                    read_blocks(&buffer, target_node->i_block[0], 1);
                    memcpy(prequest->buf, buffer.buf, (prequest->buffer_size < BLOCK_SIZE) ? prequest->buffer_size : BLOCK_SIZE);
                } else {
                    memset(prequest->buf, 0, prequest->buffer_size);
                }
                
                return 0; // Success
            }
        }
        
        offset += entry->rec_len;
    }
    
    return 2; // Not found
}

/**
 * @brief EXT2 read, read a file from file system
 * @param request All attribute will be used except is_dir for read, buffer_size will limit reading count
 * @return Error code: 0 success - 1 not a file - 2 not enough buffer - 3 not found - 4 parent folder invalid - -1 unknown
 */
int8_t read(struct EXT2DriverRequest request) {
    if (!request.buf || !request.name) {
        return -1; // Invalid parameters
    }
    
    // Validate parent inode
    if (request.parent_inode == 0 || request.parent_inode > superblock_state.s_inodes_count) {
        return 4; // Parent folder invalid
    }
    
    struct BlockBuffer buffer;
    uint32_t parent_bgd = inode_to_bgd(request.parent_inode);
    uint32_t parent_local = inode_to_local(request.parent_inode);
    
    // Read parent inode
    read_blocks(&buffer, bgdt_state.table[parent_bgd].bg_inode_table + (parent_local * INODE_SIZE) / BLOCK_SIZE, 1);
    struct EXT2Inode *parent_node = (struct EXT2Inode *)(buffer.buf + (parent_local * INODE_SIZE) % BLOCK_SIZE);
    
    // Check if parent is a directory
    if (!(parent_node->i_mode & EXT2_S_IFDIR)) {
        return 4; // Parent folder invalid
    }
    
    // Read parent directory data
    if (parent_node->i_blocks == 0 || parent_node->i_block[0] == 0) {
        return 3; // Not found
    }
    
    read_blocks(&buffer, parent_node->i_block[0], 1);
    
    // Search for the file entry
    uint32_t offset = 0;
    while (offset < BLOCK_SIZE) {
        struct EXT2DirectoryEntry *entry = get_directory_entry(buffer.buf, offset);
        if (!entry || entry->rec_len == 0) break;
        
        if (entry->inode != 0) {
            char *entry_name = get_entry_name(entry);
            if (entry_name && memcmp(entry_name, request.name, request.name_len) == 0 && 
                entry_name[request.name_len] == '\0') {
                
                // Check if it's a regular file
                if (entry->file_type != EXT2_FT_REG_FILE) {
                    return 1; // Not a file
                }
                
                // Found the file, read its inode
                uint32_t target_bgd = inode_to_bgd(entry->inode);
                uint32_t target_local = inode_to_local(entry->inode);
                
                read_blocks(&buffer, bgdt_state.table[target_bgd].bg_inode_table + (target_local * INODE_SIZE) / BLOCK_SIZE, 1);
                struct EXT2Inode *target_node = (struct EXT2Inode *)(buffer.buf + (target_local * INODE_SIZE) % BLOCK_SIZE);
                
                // Check buffer size
                if (request.buffer_size < target_node->i_size) {
                    return 2; // Not enough buffer
                }
                
                // Read file content
                uint32_t bytes_read = 0;
                for (uint32_t i = 0; i < target_node->i_blocks && i < 12; i++) {
                    if (target_node->i_block[i] == 0) break;
                    
                    read_blocks(&buffer, target_node->i_block[i], 1);
                    uint32_t bytes_to_copy = (target_node->i_size - bytes_read < BLOCK_SIZE) ? 
                                           (target_node->i_size - bytes_read) : BLOCK_SIZE;
                    memcpy((uint8_t*)request.buf + bytes_read, buffer.buf, bytes_to_copy);
                    bytes_read += bytes_to_copy;
                    
                    if (bytes_read >= target_node->i_size) break;
                }
                
                return 0; // Success
            }
        }
        
        offset += entry->rec_len;
    }
    
    return 3; // Not found
}

/**
 * @brief EXT2 write, write a file or a folder to file system
 *
 * @param All attribute will be used for write except is_dir, buffer_size == 0 then create a folder / directory. It is possible that exist file with name same as a folder
 * @return Error code: 0 success - 1 file/folder already exist - 2 invalid parent folder - -1 unknown
 */
int8_t write(struct EXT2DriverRequest *request) {
    if (!request || !request->name) {
        return -1; // Invalid parameters
    }
    
    // Validate parent inode
    if (request->parent_inode == 0 || request->parent_inode > superblock_state.s_inodes_count) {
        return 2; // Invalid parent folder
    }
    
    struct BlockBuffer buffer;
    uint32_t parent_bgd = inode_to_bgd(request->parent_inode);
    uint32_t parent_local = inode_to_local(request->parent_inode);
    
    // Read parent inode
    read_blocks(&buffer, bgdt_state.table[parent_bgd].bg_inode_table + (parent_local * INODE_SIZE) / BLOCK_SIZE, 1);
    struct EXT2Inode *parent_node = (struct EXT2Inode *)(buffer.buf + (parent_local * INODE_SIZE) % BLOCK_SIZE);
    
    // Check if parent is a directory
    if (!(parent_node->i_mode & EXT2_S_IFDIR)) {
        return 2; // Invalid parent folder
    }
    
    // Read parent directory data
    if (parent_node->i_blocks == 0 || parent_node->i_block[0] == 0) {
        return 2; // Invalid parent folder
    }
    
    uint32_t parent_data_block_lba = parent_node->i_block[0];

    read_blocks(&buffer, parent_data_block_lba, 1);
    
    // Check if file/folder already exists
    uint32_t offset = 0;
    while (offset < BLOCK_SIZE) {
        struct EXT2DirectoryEntry *entry = get_directory_entry(buffer.buf, offset);
        if (!entry || entry->rec_len == 0) break;
        
        if (entry->inode != 0) {
            char *entry_name = get_entry_name(entry);
            if (entry_name && entry_name[0] != '\0') {
                // Check exact match: same length AND same content
                uint8_t entry_len = 0;
                while (entry_name[entry_len] != '\0' && entry_len < 255) entry_len++;
                
                if (entry_len == request->name_len && 
                    memcmp(entry_name, request->name, request->name_len) == 0) {
                    return 1; // File/folder already exists
                }
            }
        }
        
        offset += entry->rec_len;
    }
    
    // Allocate new inode
    uint32_t new_inode = allocate_node();
    if (new_inode == 0) {
        return -1; // Failed to allocate inode
    }
    
    // Create new inode structure
    struct EXT2Inode new_node;
    memset(&new_node, 0, sizeof(new_node));
    
    bool is_directory = (request->buffer_size == 0);
    
    if (is_directory) {
        // Creating directory
        new_node.i_mode = EXT2_S_IFDIR;
        new_node.i_size = BLOCK_SIZE;
        new_node.i_blocks = 1;
        
        // Allocate block for directory
        new_node.i_block[0] = allocate_single_block(parent_bgd);
        if (new_node.i_block[0] == 0) {
            return -1; // Failed to allocate block
        }
        
        // Initialize directory table
        init_directory_table(&new_node, new_inode, request->parent_inode);
        
        // Update parent directory used_dirs_count
        bgdt_state.table[parent_bgd].bg_used_dirs_count++;
        memset(buffer.buf, 0, BLOCK_SIZE);
        memcpy(buffer.buf, &bgdt_state, sizeof(bgdt_state));
        write_blocks(&buffer, 2, 1);
    } else {
        // Creating regular file
        new_node.i_mode = EXT2_S_IFREG;
        new_node.i_size = request->buffer_size;
        
        if (request->buffer_size > 0 && request->buf) {
            allocate_node_blocks(request->buf, &new_node, parent_bgd);
        }
    }
    
    // Write inode to disk
    sync_node(&new_node, new_inode);
    
    // Add entry to parent directory
    read_blocks(&buffer, parent_data_block_lba, 1);
    
    // Find space for new entry
    offset = 0;
    struct EXT2DirectoryEntry *last_entry = NULL;
    while (offset < BLOCK_SIZE) {
        struct EXT2DirectoryEntry *entry = get_directory_entry(buffer.buf, offset);
        if (!entry || entry->rec_len == 0) break;
        
        last_entry = entry;
        uint32_t actual_len = get_entry_record_len(entry->name_len);
        
        if (entry->rec_len > actual_len) {
            // There's extra space in this entry
            uint32_t extra_space = entry->rec_len - actual_len;
            uint32_t needed_space = get_entry_record_len(request->name_len);
            
            if (extra_space >= needed_space) {
                // Split this entry
                entry->rec_len = actual_len;
                offset += actual_len;
                
                // Create new entry
                struct EXT2DirectoryEntry *new_entry = get_directory_entry(buffer.buf, offset);
                new_entry->inode = new_inode;
                new_entry->name_len = request->name_len;
                new_entry->file_type = is_directory ? EXT2_FT_DIR : EXT2_FT_REG_FILE;
                new_entry->rec_len = extra_space;
                
                // Copy name
                memcpy((uint8_t*)new_entry + sizeof(struct EXT2DirectoryEntry), request->name, request->name_len);
                
                // Write updated directory
                write_blocks(&buffer, parent_data_block_lba, 1);
                return 0; // Success
            }
        }
        
        offset += entry->rec_len;
    }
    
    // If we reach here, we need to add at the end
    if (last_entry && offset < BLOCK_SIZE) {
        uint32_t needed_space = get_entry_record_len(request->name_len);
        uint32_t available_space = BLOCK_SIZE - offset;
        
        if (available_space >= needed_space) {
            struct EXT2DirectoryEntry *new_entry = get_directory_entry(buffer.buf, offset);
            new_entry->inode = new_inode;
            new_entry->name_len = request->name_len;
            new_entry->file_type = is_directory ? EXT2_FT_DIR : EXT2_FT_REG_FILE;
            new_entry->rec_len = available_space;
            
            // Copy name
            memcpy((uint8_t*)new_entry + sizeof(struct EXT2DirectoryEntry), request->name, request->name_len);
            
            // Write updated directory
            write_blocks(&buffer, parent_data_block_lba, 1);
            return 0; // Success
        }
    }
    
    return -1; // Failed to add directory entry
}

/**
 * @brief EXT2 delete, delete a file or empty directory in file system
 *  @param request buf and buffer_size is unused, is_dir == true means delete folder (possible file with name same as folder)
 * @return Error code: 0 success - 1 not found - 2 folder is not empty - 3 parent folder invalid -1 unknown
 */
int8_t delete(struct EXT2DriverRequest request) {
    if (!request.name) {
        return -1; // Invalid parameters
    }
    
    // Validate parent inode
    if (request.parent_inode == 0 || request.parent_inode > superblock_state.s_inodes_count) {
        return 3; // Parent folder invalid
    }
    
    struct BlockBuffer buffer;
    uint32_t parent_bgd = inode_to_bgd(request.parent_inode);
    uint32_t parent_local = inode_to_local(request.parent_inode);
    
    // Read parent inode
    read_blocks(&buffer, bgdt_state.table[parent_bgd].bg_inode_table + (parent_local * INODE_SIZE) / BLOCK_SIZE, 1);
    struct EXT2Inode *parent_node = (struct EXT2Inode *)(buffer.buf + (parent_local * INODE_SIZE) % BLOCK_SIZE);
    
    // Check if parent is a directory
    if (!(parent_node->i_mode & EXT2_S_IFDIR)) {
        return 3; // Parent folder invalid
    }
    
    // Read parent directory data
    if (parent_node->i_blocks == 0 || parent_node->i_block[0] == 0) {
        return 1; // Not found
    }
    
    read_blocks(&buffer, parent_node->i_block[0], 1);
    
    // Search for the entry to delete
    uint32_t offset = 0;
    struct EXT2DirectoryEntry *prev_entry = NULL;
    
    while (offset < BLOCK_SIZE) {
        struct EXT2DirectoryEntry *entry = get_directory_entry(buffer.buf, offset);
        if (!entry || entry->rec_len == 0) break;
        
        if (entry->inode != 0) {
            char *entry_name = get_entry_name(entry);
            if (entry_name && memcmp(entry_name, request.name, request.name_len) == 0 && 
                entry_name[request.name_len] == '\0') {
                
                // Found the entry to delete
                uint32_t target_inode = entry->inode;
                
                // Check if it's the right type (directory vs file)
                if (request.is_directory && entry->file_type != EXT2_FT_DIR) {
                    return 1; // Not found (wrong type)
                }
                if (!request.is_directory && entry->file_type != EXT2_FT_REG_FILE) {
                    return 1; // Not found (wrong type)
                }
                
                // If it's a directory, check if it's empty
                if (request.is_directory) {
                    if (!is_directory_empty(target_inode)) {
                        return 2; // Folder is not empty
                    }
                    
                    // Update directory count
                    bgdt_state.table[parent_bgd].bg_used_dirs_count--;
                    struct BlockBuffer temp_buffer;
                    memset(temp_buffer.buf, 0, BLOCK_SIZE);
                    memcpy(temp_buffer.buf, &bgdt_state, sizeof(bgdt_state));
                    write_blocks(&temp_buffer, 2, 1);
                }
                
                // Deallocate the inode and its blocks
                deallocate_node(target_inode);
                
                // Remove entry from directory
                if (prev_entry) {
                    // Merge with previous entry
                    prev_entry->rec_len += entry->rec_len;
                } else {
                    // This is the first entry, mark as deleted
                    entry->inode = 0;
                    entry->name_len = 0;
                }
                
                // Write updated directory
                write_blocks(&buffer, parent_node->i_block[0], 1);
                return 0; // Success
            }
        }
        
        prev_entry = entry;
        offset += entry->rec_len;
    }
    
    return 1; // Not found
}

/* =============================== MEMORY ==========================================*/

/**
 * @brief get a free inode from the disk, assuming it is always
 * available
 * @return new inode
 */
uint32_t allocate_node(void) {
    struct BlockBuffer buffer;
    
    // Search through all block groups
    for (uint32_t bgd_idx = 0; bgd_idx < GROUPS_COUNT; bgd_idx++) {
        if (bgdt_state.table[bgd_idx].bg_free_inodes_count == 0) {
            continue; // No free inodes in this group
        }
        
        // Read inode bitmap
        read_blocks(&buffer, bgdt_state.table[bgd_idx].bg_inode_bitmap, 1);
        
        // Find first free inode
        for (uint32_t byte_idx = 0; byte_idx < BLOCK_SIZE; byte_idx++) {
            if (buffer.buf[byte_idx] != 0xFF) { // Not all bits are set
                for (uint32_t bit_idx = 0; bit_idx < 8; bit_idx++) {
                    if (!(buffer.buf[byte_idx] & (1 << bit_idx))) {
                        // Found free inode
                        uint32_t local_inode = byte_idx * 8 + bit_idx;
                        uint32_t global_inode = bgd_idx * INODES_PER_GROUP + local_inode + 1;
                        
                        if (local_inode >= INODES_PER_GROUP) continue;
                        
                        // Mark inode as used
                        buffer.buf[byte_idx] |= (1 << bit_idx);
                        write_blocks(&buffer, bgdt_state.table[bgd_idx].bg_inode_bitmap, 1);
                        
                        // Update block group descriptor
                        bgdt_state.table[bgd_idx].bg_free_inodes_count--;
                        superblock_state.s_free_inodes_count--;
                        
                        // Write updated BGDT and superblock
                        memset(buffer.buf, 0, BLOCK_SIZE);
                        memcpy(buffer.buf, &bgdt_state, sizeof(bgdt_state));
                        write_blocks(&buffer, 2, 1);
                        
                        memset(buffer.buf, 0, BLOCK_SIZE);
                        memcpy(buffer.buf, &superblock_state, sizeof(superblock_state));
                        write_blocks(&buffer, 1, 1);
                        
                        return global_inode;
                    }
                }
            }
        }
    }
    
    return 0; // No free inode available
} 

/**
 * @brief deallocate a single block
 * @param block_num block number to deallocate
 */
void deallocate_single_block(uint32_t block_num) {
    if (block_num == 0) return;
    
    struct BlockBuffer buffer;
    uint32_t bgd_index = (block_num - 1) / BLOCKS_PER_GROUP;
    uint32_t local_block = (block_num - 1) % BLOCKS_PER_GROUP;
    
    if (bgd_index >= GROUPS_COUNT) return;
    
    // Read block bitmap
    read_blocks(&buffer, bgdt_state.table[bgd_index].bg_block_bitmap, 1);
    
    // Mark block as free
    uint32_t byte_idx = local_block / 8;
    uint32_t bit_idx = local_block % 8;
    
    if (byte_idx < BLOCK_SIZE) {
        buffer.buf[byte_idx] &= ~(1 << bit_idx);
        write_blocks(&buffer, bgdt_state.table[bgd_index].bg_block_bitmap, 1);
        
        // Update counters
        bgdt_state.table[bgd_index].bg_free_blocks_count++;
        superblock_state.s_free_blocks_count++;
        
        // Write updated BGDT and superblock
        memset(buffer.buf, 0, BLOCK_SIZE);
        memcpy(buffer.buf, &bgdt_state, sizeof(bgdt_state));
        write_blocks(&buffer, 2, 1);
        
        memset(buffer.buf, 0, BLOCK_SIZE);
        memcpy(buffer.buf, &superblock_state, sizeof(superblock_state));
        write_blocks(&buffer, 1, 1);
    }
}

/**
 * @brief deallocate node from the disk, will also deallocate its used blocks
 * also all of the blocks of indirect blocks if necessary
 * @param inode that needs to be deallocated
 */
void deallocate_node(uint32_t inode) {
    if (inode == 0) return;
    
    struct BlockBuffer buffer;
    uint32_t bgd_index = inode_to_bgd(inode);
    uint32_t local_inode = inode_to_local(inode);
    
    // Read the inode
    read_blocks(&buffer, bgdt_state.table[bgd_index].bg_inode_table + (local_inode * INODE_SIZE) / BLOCK_SIZE, 1);
    struct EXT2Inode *node = (struct EXT2Inode *)(buffer.buf + (local_inode * INODE_SIZE) % BLOCK_SIZE);
    
    // Deallocate all data blocks (only direct blocks for simplicity)
    for (uint32_t i = 0; i < 12; i++) {
        if (node->i_block[i] != 0) {
            deallocate_single_block(node->i_block[i]);
        }
    }
    
    // Clear the inode
    memset(node, 0, sizeof(struct EXT2Inode));
    write_blocks(&buffer, bgdt_state.table[bgd_index].bg_inode_table + (local_inode * INODE_SIZE) / BLOCK_SIZE, 1);
    
    // Mark inode as free in bitmap
    read_blocks(&buffer, bgdt_state.table[bgd_index].bg_inode_bitmap, 1);
    uint32_t byte_idx = local_inode / 8;
    uint32_t bit_idx = local_inode % 8;
    
    if (byte_idx < BLOCK_SIZE) {
        buffer.buf[byte_idx] &= ~(1 << bit_idx);
        write_blocks(&buffer, bgdt_state.table[bgd_index].bg_inode_bitmap, 1);
        
        // Update counters
        bgdt_state.table[bgd_index].bg_free_inodes_count++;
        superblock_state.s_free_inodes_count++;
        
        // Write updated BGDT and superblock
        memset(buffer.buf, 0, BLOCK_SIZE);
        memcpy(buffer.buf, &bgdt_state, sizeof(bgdt_state));
        write_blocks(&buffer, 2, 1);
        
        memset(buffer.buf, 0, BLOCK_SIZE);
        memcpy(buffer.buf, &superblock_state, sizeof(superblock_state));
        write_blocks(&buffer, 1, 1);
    }
}

/**
 * @brief deallocate node blocks
 * @param locations node->block
 * @param blocks number of blocks
 */
void deallocate_blocks(void *loc, uint32_t blocks) {
    if (!loc) return;
    
    uint32_t *block_array = (uint32_t*)loc;
    for (uint32_t i = 0; i < blocks; i++) {
        if (block_array[i] != 0) {
            deallocate_single_block(block_array[i]);
        }
    }
}

/**
 * @brief deallocate block from the disk
 * @param locations block locations
 * @param blocks number of blocks
 * @param bitmap block bitmap
 * @param depth depth of the block
 * @param last_bgd last bgd that is used
 * @param bgd_loaded whether bgd is loaded or not
 * @return new last bgd
 */
uint32_t deallocate_block(uint32_t *locations, uint32_t blocks, struct BlockBuffer *bitmap, uint32_t depth __attribute__((unused)), uint32_t *last_bgd, bool bgd_loaded __attribute__((unused))) {
    if (!locations || !bitmap || !last_bgd) return 0;
    
    for (uint32_t i = 0; i < blocks; i++) {
        if (locations[i] != 0) {
            deallocate_single_block(locations[i]);
        }
    }
    
    return *last_bgd;
}

/**
 * @brief Allocate a single free block from disk
 * @param preferred_bgd Preferred block group to allocate from
 * @return Block number, or 0 if no free blocks
 */
uint32_t allocate_single_block(uint32_t preferred_bgd) {
    struct BlockBuffer buffer;
    
    // Try preferred block group first
    for (uint32_t bgd_idx = preferred_bgd; bgd_idx < GROUPS_COUNT + preferred_bgd; bgd_idx++) {
        uint32_t current_bgd = bgd_idx % GROUPS_COUNT;
        
        if (bgdt_state.table[current_bgd].bg_free_blocks_count == 0) {
            continue; // No free blocks in this group
        }
        
        // Read block bitmap
        read_blocks(&buffer, bgdt_state.table[current_bgd].bg_block_bitmap, 1);
        
        // Find first free block
        for (uint32_t byte_idx = 0; byte_idx < BLOCK_SIZE; byte_idx++) {
            if (buffer.buf[byte_idx] != 0xFF) { // Not all bits are set
                for (uint32_t bit_idx = 0; bit_idx < 8; bit_idx++) {
                    if (!(buffer.buf[byte_idx] & (1 << bit_idx))) {
                        // Found free block
                        uint32_t local_block = byte_idx * 8 + bit_idx;
                        uint32_t global_block = current_bgd * BLOCKS_PER_GROUP + local_block;
                        
                        if (local_block >= BLOCKS_PER_GROUP) continue;
                        
                        // Mark block as used
                        buffer.buf[byte_idx] |= (1 << bit_idx);
                        write_blocks(&buffer, bgdt_state.table[current_bgd].bg_block_bitmap, 1);
                        
                        // Update block group descriptor
                        bgdt_state.table[current_bgd].bg_free_blocks_count--;
                        superblock_state.s_free_blocks_count--;
                        
                        // Write updated BGDT and superblock
                        memset(buffer.buf, 0, BLOCK_SIZE);
                        memcpy(buffer.buf, &bgdt_state, sizeof(bgdt_state));
                        write_blocks(&buffer, 2, 1);
                        
                        memset(buffer.buf, 0, BLOCK_SIZE);
                        memcpy(buffer.buf, &superblock_state, sizeof(superblock_state));
                        write_blocks(&buffer, 1, 1);
                        
                        return global_block;
                    }
                }
            }
        }
    }
    
    return 0; // No free block available
}

/**
 * @brief write node->block in the given node, will allocate
 * at least node->blocks number of blocks, if first 12 item of node-> block
 * is not enough, will use indirect blocks
 * @param ptr the buffer that needs to be written
 * @param node pointer of the node
 * @param preffered_bgd it is located at the node inode bgd
 * 
 * @attention only implement until doubly indirect block, if you want to implement triply indirect block please increase the storage size to at least 256MB
 */
void allocate_node_blocks(void *ptr, struct EXT2Inode *node, uint32_t preferred_bgd) {
    if (!ptr || !node) return;
    
    struct BlockBuffer buffer;
    uint32_t bytes_written = 0;
    uint32_t blocks_needed = (node->i_size + BLOCK_SIZE - 1) / BLOCK_SIZE;
    
    // Direct blocks (first 12 blocks)
    for (uint32_t i = 0; i < 12 && i < blocks_needed; i++) {
        if (node->i_block[i] == 0) {
            node->i_block[i] = allocate_single_block(preferred_bgd);
            if (node->i_block[i] == 0) return; // Failed to allocate
        }
        
        // Write data to this block
        uint32_t bytes_to_write = (node->i_size - bytes_written < BLOCK_SIZE) ? 
                                  (node->i_size - bytes_written) : BLOCK_SIZE;
        memset(buffer.buf, 0, BLOCK_SIZE);
        memcpy(buffer.buf, (uint8_t*)ptr + bytes_written, bytes_to_write);
        write_blocks(&buffer, node->i_block[i], 1);
        
        bytes_written += bytes_to_write;
        if (bytes_written >= node->i_size) break;
    }
    
    node->i_blocks = (blocks_needed < 12) ? blocks_needed : 12;
    
    // For simplicity, we only implement direct blocks in this basic implementation
    // Indirect blocks would require more complex logic
}

/**
 * @brief update the node to the disk
 * @param node pointer of node
 * @param inode location of the node
 */
void sync_node(struct EXT2Inode *node, uint32_t inode) {
    if (!node || inode == 0) return;
    
    uint32_t bgd_index = inode_to_bgd(inode);
    uint32_t local_inode = inode_to_local(inode);
    
    struct BlockBuffer buffer;
    uint32_t inode_block = bgdt_state.table[bgd_index].bg_inode_table + (local_inode * INODE_SIZE) / BLOCK_SIZE;
    uint32_t inode_offset = (local_inode * INODE_SIZE) % BLOCK_SIZE;
    
    // Read the inode table block
    read_blocks(&buffer, inode_block, 1);
    
    // Update the inode in the buffer
    memcpy(buffer.buf + inode_offset, node, sizeof(struct EXT2Inode));
    
    // Write back to disk
    write_blocks(&buffer, inode_block, 1);
}