#ifndef LS_H_
#define LS_H_
#include "user-shell.h"
#include "header/filesystem/ext2.h"

/**
 * Linux ls command but only the current directory
 * @param curr_inode the current inode
 */
void ls(uint32_t curr_inode);

#endif