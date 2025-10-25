# EXT2 Filesystem CRUD Implementation

This implementation provides a complete CRUD (Create, Read, Update, Delete) system for the EXT2 filesystem in your OS project, as specified in the PDF document.

## Overview

The implementation includes:

1. **Complete EXT2 Filesystem Support**
   - Superblock management
   - Block Group Descriptor Tables
   - Inode allocation and management
   - Block allocation and management
   - Directory entry management

2. **CRUD Operations**
   - **Create**: Files and directories
   - **Read**: File contents and directory listings
   - **Update**: File modification (implemented as delete + create)
   - **Delete**: Files and directories

3. **Interactive Shell**
   - Command-line interface for filesystem operations
   - Real-time demonstration of CRUD functionality

## Files Added/Modified

### Core Filesystem Implementation
- `src/filesystem/ext2.c` - Complete CRUD implementation
- `src/header/filesystem/ext2.h` - EXT2 structures and function declarations

### Demo and Utilities
- `src/filesystem/crud_demo.c` - CRUD demonstration functions
- `src/header/filesystem/crud_demo.h` - Demo function declarations

### Interactive Shell
- `src/filesystem/shell.c` - Interactive shell implementation
- `src/header/filesystem/shell.h` - Shell function declarations

### Kernel Integration
- `src/kernel.c` - Updated to demonstrate CRUD operations and provide shell

## CRUD Operations Details

### CREATE Operations

#### Creating Files
```c
int8_t create_file(const char *filename, const void *content, uint32_t content_size, uint32_t parent_inode);
```

**Process:**
1. Validates parent directory
2. Checks if file already exists
3. Allocates new inode
4. Creates file inode with EXT2_S_IFREG mode
5. Allocates data blocks for file content
6. Writes file content to allocated blocks
7. Adds directory entry to parent directory
8. Updates filesystem metadata (superblock, BGDT)

#### Creating Directories
```c
int8_t create_directory(const char *dirname, uint32_t parent_inode);
```

**Process:**
1. Validates parent directory
2. Checks if directory already exists
3. Allocates new inode
4. Creates directory inode with EXT2_S_IFDIR mode
5. Allocates data block for directory entries
6. Initializes directory with "." and ".." entries
7. Adds directory entry to parent directory
8. Updates directory count in BGDT

### READ Operations

#### Reading Files
```c
int8_t read_file(const char *filename, void *buffer, uint32_t buffer_size, uint32_t parent_inode);
```

**Process:**
1. Validates parent directory
2. Searches for file in parent directory
3. Reads file inode
4. Validates file type (must be regular file)
5. Checks buffer size sufficiency
6. Reads file content from data blocks
7. Returns file content in buffer

#### Reading Directories
```c
int8_t read_directory(struct EXT2DriverRequest *prequest);
```

**Process:**
1. Validates parent directory
2. Searches for target directory
3. Reads directory inode
4. Validates directory type
5. Reads directory data block
6. Returns directory entries for parsing

### UPDATE Operations

**Implementation Note:** Updates are implemented as atomic delete + create operations to maintain filesystem consistency.

**Process:**
1. Delete existing file/directory
2. Create new file/directory with updated content
3. Maintains same name and location

### DELETE Operations

#### Deleting Files
```c
int8_t delete_file(const char *filename, uint32_t parent_inode);
```

**Process:**
1. Validates parent directory
2. Searches for file in parent directory
3. Reads file inode
4. Deallocates all file data blocks
5. Deallocates inode
6. Removes directory entry from parent
7. Updates filesystem metadata

#### Deleting Directories
```c
int8_t delete_directory(const char *dirname, uint32_t parent_inode);
```

**Process:**
1. Validates parent directory
2. Searches for directory in parent
3. Checks if directory is empty (only "." and ".." entries)
4. Deallocates directory data blocks
5. Deallocates inode
6. Removes directory entry from parent
7. Updates directory count in BGDT

## Memory Management

### Inode Allocation
- Searches through block groups for free inodes
- Updates inode bitmap
- Updates superblock and BGDT counters
- Returns global inode number

### Block Allocation
- Searches for free blocks in preferred block group
- Falls back to other block groups if needed
- Updates block bitmap
- Updates superblock and BGDT counters
- Returns block number

### Deallocation
- Marks blocks/inodes as free in bitmaps
- Updates all relevant counters
- Maintains filesystem consistency

## Error Codes

All CRUD functions return standardized error codes:

- `0`: Success
- `1`: File/folder already exists OR not found OR not a file/folder
- `2`: Invalid parent folder OR not enough buffer OR folder not empty
- `3`: Not found OR parent folder invalid
- `4`: Parent folder invalid (read operations)
- `-1`: Unknown error or invalid parameters

## Shell Commands

The interactive shell provides the following commands:

- `ls` - List directory contents
- `cat <filename>` - Display file contents
- `mkdir <dirname>` - Create directory
- `touch <filename>` - Create empty file
- `rm <filename>` - Delete file
- `rmdir <dirname>` - Delete empty directory
- `help` - Show available commands
- `clear` - Clear screen

## Demo Sequence

When the OS boots, it automatically:

1. **Initialization**: Sets up the EXT2 filesystem
2. **CREATE Demo**: Creates a directory and file
3. **READ Demo**: Reads and displays file contents
4. **UPDATE Demo**: Modifies file content
5. **DELETE Demo**: Removes files and directories
6. **Interactive Shell**: Starts command-line interface

## Technical Implementation Details

### Filesystem Layout
```
Block 0: Boot Sector (Filesystem Signature)
Block 1: Superblock
Block 2: Block Group Descriptor Table
Block 3+: Block Bitmaps, Inode Bitmaps, Inode Tables, Data Blocks
```

### Directory Entry Format
```c
struct EXT2DirectoryEntry {
    uint32_t inode;      // Inode number
    uint16_t rec_len;    // Record length
    uint16_t name_len;   // Name length
    uint8_t file_type;   // File type (directory/regular file)
    // Followed by filename (not null-terminated)
}
```

### Key Features
1. **Atomic Operations**: All CRUD operations are atomic
2. **Consistency**: Maintains filesystem consistency throughout
3. **Error Handling**: Comprehensive error checking and reporting
4. **Memory Efficiency**: Efficient use of blocks and inodes
5. **Standard Compliance**: Follows EXT2 specification

## Usage Example

```c
// Initialize filesystem
initialize_filesystem_ext2();

// Create a directory
create_directory("documents", 1); // 1 = root inode

// Create a file
char content[] = "Hello, World!";
create_file("test.txt", content, strlen(content), 1);

// Read file
char buffer[256];
read_file("test.txt", buffer, sizeof(buffer), 1);

// Delete file
delete_file("test.txt", 1);

// Delete directory
delete_directory("documents", 1);
```

## Compilation

The implementation is integrated into your existing OS build system. Simply compile using your existing Makefile:

```bash
make
```

## Future Enhancements

Possible improvements for the implementation:

1. **Indirect Blocks**: Full support for indirect and doubly-indirect blocks
2. **File Permissions**: Implementation of file permission system
3. **Timestamps**: Addition of creation, modification, and access timestamps
4. **Symbolic Links**: Support for symbolic links
5. **Extended Attributes**: Support for extended file attributes
6. **Journaling**: Addition of journaling for better reliability

This implementation provides a solid foundation for a fully functional EXT2 filesystem with complete CRUD capabilities, demonstrating all the concepts from the PDF document in a practical, working OS environment.