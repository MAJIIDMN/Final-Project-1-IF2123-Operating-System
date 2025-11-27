#ifndef MKDIR_H_
#define MKDIR_H_
#include "user-shell.h"
#include "../filesystem/ext2.h"

/**
 * @brief linux mkdir attempt
 * @param arg directory name
 * @param curr_dir_inode current directory inode to be written
 */
void mkdir(char* arg, uint32_t curr_dir_inode);

#endif