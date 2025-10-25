#ifndef _CRUD_DEMO_H
#define _CRUD_DEMO_H

#include <stdint.h>

/**
 * @brief Demo function to test CRUD operations
 * This function demonstrates Create, Read, Update, Delete operations on the EXT2 filesystem
 */
void ext2_crud_demo(void);

/**
 * @brief Helper function to create a file
 * @param filename Name of the file to create
 * @param content Content to write to the file
 * @param content_size Size of the content
 * @param parent_inode Parent directory inode
 * @return Error code: 0 success, non-zero error
 */
int8_t create_file(const char *filename, const void *content, uint32_t content_size, uint32_t parent_inode);

/**
 * @brief Helper function to create a directory
 * @param dirname Name of the directory to create
 * @param parent_inode Parent directory inode
 * @return Error code: 0 success, non-zero error
 */
int8_t create_directory(const char *dirname, uint32_t parent_inode);

/**
 * @brief Helper function to read a file
 * @param filename Name of the file to read
 * @param buffer Buffer to store the file content
 * @param buffer_size Size of the buffer
 * @param parent_inode Parent directory inode
 * @return Error code: 0 success, non-zero error
 */
int8_t read_file(const char *filename, void *buffer, uint32_t buffer_size, uint32_t parent_inode);

/**
 * @brief Helper function to delete a file
 * @param filename Name of the file to delete
 * @param parent_inode Parent directory inode
 * @return Error code: 0 success, non-zero error
 */
int8_t delete_file(const char *filename, uint32_t parent_inode);

/**
 * @brief Helper function to delete a directory
 * @param dirname Name of the directory to delete
 * @param parent_inode Parent directory inode
 * @return Error code: 0 success, non-zero error
 */
int8_t delete_directory(const char *dirname, uint32_t parent_inode);

/**
 * @brief List directory contents
 * @param dirname Name of the directory to list (or NULL for current directory)
 * @param buffer Buffer to store directory data
 * @param buffer_size Size of the buffer
 * @param parent_inode Parent directory inode
 * @return Error code: 0 success, non-zero error
 */
int8_t list_directory(const char *dirname, void *buffer, uint32_t buffer_size, uint32_t parent_inode);

#endif