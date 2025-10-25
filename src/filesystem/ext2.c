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
uint32_t inode_to_bgd(uint32_t inode);

/**
 * @brief get inode local index in the corrresponding bgd
 * @param inode 1 to INODES_PER_GROUP * GROUP_COUNT
 * @return local index
 */
uint32_t inode_to_local(uint32_t inode);

/**
 * @brief create a new directory using given node
 * first item of directory table is its node location (name will be .)
 * second item of directory is its parent location (name will be ..)
 * @param node pointer of inode
 * @param inode inode that already allocated
 * @param parent_inode inode of parent directory (if root directory, the parent is itself)
 */
void init_directory_table(struct EXT2Inode *node, uint32_t inode, uint32_t parent_inode);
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
bool is_directory_empty(uint32_t inode);



/* =============================== CRUD FUNC ======================================== */

/**
 * @brief EXT2 Folder / Directory read
 * @param request buf point to struct EXT2 Directory
 * @return Error code: 0 success - 1 not a folder - 2 not found - 3 parent folder invalid - -1 unknown
 */
int8_t read_directory(struct EXT2DriverRequest *prequest);

/**
 * @brief EXT2 read, read a file from file system
 * @param request All attribute will be used except is_dir for read, buffer_size will limit reading count
 * @return Error code: 0 success - 1 not a file - 2 not enough buffer - 3 not found - 4 parent folder invalid - -1 unknown
 */
int8_t read(struct EXT2DriverRequest request);

/**
 * @brief EXT2 write, write a file or a folder to file system
 *
 * @param All attribute will be used for write except is_dir, buffer_size == 0 then create a folder / directory. It is possible that exist file with name same as a folder
 * @return Error code: 0 success - 1 file/folder already exist - 2 invalid parent folder - -1 unknown
 */
int8_t write(struct EXT2DriverRequest *request);

/**
 * @brief EXT2 delete, delete a file or empty directory in file system
 *  @param request buf and buffer_size is unused, is_dir == true means delete folder (possible file with name same as folder)
 * @return Error code: 0 success - 1 not found - 2 folder is not empty - 3 parent folder invalid -1 unknown
 */
int8_t delete(struct EXT2DriverRequest request);

/* =============================== MEMORY ==========================================*/

/**
 * @brief get a free inode from the disk, assuming it is always
 * available
 * @return new inode
 */
uint32_t allocate_node(void); 

/**
 * @brief deallocate node from the disk, will also deallocate its used blocks
 * also all of the blocks of indirect blocks if necessary
 * @param inode that needs to be deallocated
 */
void deallocate_node(uint32_t inode);

/**
 * @brief deallocate node blocks
 * @param locations node->block
 * @param blocks number of blocks
 */
void deallocate_blocks(void *loc, uint32_t blocks);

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
uint32_t deallocate_block(uint32_t *locations, uint32_t blocks, struct BlockBuffer *bitmap, uint32_t depth, uint32_t *last_bgd, bool bgd_loaded);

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
void allocate_node_blocks(void *ptr, struct EXT2Inode *node, uint32_t prefered_bgd);

/**
 * @brief update the node to the disk
 * @param node pointer of node
 * @param inode location of the node
 */
void sync_node(struct EXT2Inode *node, uint32_t inode);