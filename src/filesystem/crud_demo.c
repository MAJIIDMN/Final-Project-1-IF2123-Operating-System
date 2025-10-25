#include "header/filesystem/ext2.h"
#include "header/stdlib/string.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Demo function to test CRUD operations
 * This function demonstrates Create, Read, Update, Delete operations on the EXT2 filesystem
 */
void ext2_crud_demo(void) {
    // Initialize filesystem
    initialize_filesystem_ext2();
    
    struct EXT2DriverRequest request;
    char buffer[1024];
    int8_t result;
    
    // === CREATE OPERATIONS ===
    
    // Create a directory in root (inode 1 is root)
    request.buf = NULL;
    request.name = "test_dir";
    request.name_len = 8;
    request.parent_inode = 1;
    request.buffer_size = 0; // 0 means create directory
    request.is_directory = true;
    
    result = write(&request);
    if (result == 0) {
        // Directory created successfully
    } else {
        // Handle error: result contains error code
    }
    
    // Create a file with some content
    char file_content[] = "Hello, World! This is a test file.";
    request.buf = file_content;
    request.name = "test_file.txt";
    request.name_len = 13;
    request.parent_inode = 1;
    request.buffer_size = sizeof(file_content) - 1; // Exclude null terminator
    request.is_directory = false;
    
    result = write(&request);
    if (result == 0) {
        // File created successfully
    } else {
        // Handle error: result contains error code
    }
    
    // === READ OPERATIONS ===
    
    // Read directory contents
    memset(buffer, 0, sizeof(buffer));
    request.buf = buffer;
    request.name = "test_dir";
    request.name_len = 8;
    request.parent_inode = 1;
    request.buffer_size = sizeof(buffer);
    request.is_directory = true;
    
    result = read_directory(&request);
    if (result == 0) {
        // Directory read successfully, buffer contains directory entries
        // Parse directory entries to see contents
    } else {
        // Handle error: result contains error code
    }
    
    // Read file contents
    memset(buffer, 0, sizeof(buffer));
    request.buf = buffer;
    request.name = "test_file.txt";
    request.name_len = 13;
    request.parent_inode = 1;
    request.buffer_size = sizeof(buffer);
    
    result = read(request);
    if (result == 0) {
        // File read successfully, buffer contains file content
        // buffer now contains: "Hello, World! This is a test file."
    } else {
        // Handle error: result contains error code
    }
    
    // === UPDATE OPERATIONS ===
    // Note: Update is implemented as delete + create in this simple implementation
    
    // Delete the old file
    request.name = "test_file.txt";
    request.name_len = 13;
    request.parent_inode = 1;
    request.is_directory = false;
    
    result = delete(request);
    if (result == 0) {
        // File deleted successfully
        
        // Create updated file with new content
        char updated_content[] = "Hello, World! This is an updated test file.";
        request.buf = updated_content;
        request.name = "test_file.txt";
        request.name_len = 13;
        request.parent_inode = 1;
        request.buffer_size = sizeof(updated_content) - 1;
        request.is_directory = false;
        
        result = write(&request);
        if (result == 0) {
            // File updated successfully
        }
    }
    
    // === DELETE OPERATIONS ===
    
    // Delete file
    request.name = "test_file.txt";
    request.name_len = 13;
    request.parent_inode = 1;
    request.is_directory = false;
    
    result = delete(request);
    if (result == 0) {
        // File deleted successfully
    } else {
        // Handle error: result contains error code
    }
    
    // Delete directory (only works if directory is empty)
    request.name = "test_dir";
    request.name_len = 8;
    request.parent_inode = 1;
    request.is_directory = true;
    
    result = delete(request);
    if (result == 0) {
        // Directory deleted successfully
    } else if (result == 2) {
        // Directory is not empty
    } else {
        // Handle other errors
    }
}

/**
 * @brief Helper function to create a file
 * @param filename Name of the file to create
 * @param content Content to write to the file
 * @param content_size Size of the content
 * @param parent_inode Parent directory inode
 * @return Error code: 0 success, non-zero error
 */
int8_t create_file(const char *filename, const void *content, uint32_t content_size, uint32_t parent_inode) {
    struct EXT2DriverRequest request;
    request.buf = (void*)content;
    request.name = (char*)filename;
    request.name_len = 0;
    
    // Calculate name length
    const char *ptr = filename;
    while (*ptr != '\0') {
        request.name_len++;
        ptr++;
    }
    
    request.parent_inode = parent_inode;
    request.buffer_size = content_size;
    request.is_directory = false;
    
    return write(&request);
}

/**
 * @brief Helper function to create a directory
 * @param dirname Name of the directory to create
 * @param parent_inode Parent directory inode
 * @return Error code: 0 success, non-zero error
 */
int8_t create_directory(const char *dirname, uint32_t parent_inode) {
    struct EXT2DriverRequest request;
    request.buf = NULL;
    request.name = (char*)dirname;
    request.name_len = 0;
    
    // Calculate name length
    const char *ptr = dirname;
    while (*ptr != '\0') {
        request.name_len++;
        ptr++;
    }
    
    request.parent_inode = parent_inode;
    request.buffer_size = 0; // 0 indicates directory creation
    request.is_directory = true;
    
    return write(&request);
}

/**
 * @brief Helper function to read a file
 * @param filename Name of the file to read
 * @param buffer Buffer to store the file content
 * @param buffer_size Size of the buffer
 * @param parent_inode Parent directory inode
 * @return Error code: 0 success, non-zero error
 */
int8_t read_file(const char *filename, void *buffer, uint32_t buffer_size, uint32_t parent_inode) {
    struct EXT2DriverRequest request;
    request.buf = buffer;
    request.name = (char*)filename;
    request.name_len = 0;
    
    // Calculate name length
    const char *ptr = filename;
    while (*ptr != '\0') {
        request.name_len++;
        ptr++;
    }
    
    request.parent_inode = parent_inode;
    request.buffer_size = buffer_size;
    
    return read(request);
}

/**
 * @brief Helper function to delete a file
 * @param filename Name of the file to delete
 * @param parent_inode Parent directory inode
 * @return Error code: 0 success, non-zero error
 */
int8_t delete_file(const char *filename, uint32_t parent_inode) {
    struct EXT2DriverRequest request;
    request.name = (char*)filename;
    request.name_len = 0;
    
    // Calculate name length
    const char *ptr = filename;
    while (*ptr != '\0') {
        request.name_len++;
        ptr++;
    }
    
    request.parent_inode = parent_inode;
    request.is_directory = false;
    
    return delete(request);
}

/**
 * @brief Helper function to delete a directory
 * @param dirname Name of the directory to delete
 * @param parent_inode Parent directory inode
 * @return Error code: 0 success, non-zero error
 */
int8_t delete_directory(const char *dirname, uint32_t parent_inode) {
    struct EXT2DriverRequest request;
    request.name = (char*)dirname;
    request.name_len = 0;
    
    // Calculate name length
    const char *ptr = dirname;
    while (*ptr != '\0') {
        request.name_len++;
        ptr++;
    }
    
    request.parent_inode = parent_inode;
    request.is_directory = true;
    
    return delete(request);
}

/**
 * @brief List directory contents
 * @param dirname Name of the directory to list (or NULL for current directory)
 * @param buffer Buffer to store directory data
 * @param buffer_size Size of the buffer
 * @param parent_inode Parent directory inode
 * @return Error code: 0 success, non-zero error
 */
int8_t list_directory(const char *dirname, void *buffer, uint32_t buffer_size, uint32_t parent_inode) {
    struct EXT2DriverRequest request;
    request.buf = buffer;
    request.name = (char*)dirname;
    request.name_len = 0;
    
    if (dirname) {
        // Calculate name length
        const char *ptr = dirname;
        while (*ptr != '\0') {
            request.name_len++;
            ptr++;
        }
    }
    
    request.parent_inode = parent_inode;
    request.buffer_size = buffer_size;
    request.is_directory = true;
    
    return read_directory(&request);
}