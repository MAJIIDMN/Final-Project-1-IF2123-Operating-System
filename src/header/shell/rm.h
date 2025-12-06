#ifndef RM_H_
#define RM_H_
#include "user-shell.h"


/**
 * @brief linux remove implementation
 * @param arg file or dir name to be removed
 * @param curr_dir_inode current directory inode
 */
void rm(char* arg, uint32_t curr_dir_inode);

#endif