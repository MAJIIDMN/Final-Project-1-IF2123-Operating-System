#ifndef CAT_H_
#define CAT_H_

#include "user-shell.h"
#include "../filesystem/ext2.h"

/**
 * @brief linux cat but only the file in the same directory
 * @param arg file to be read
 * @param curr_dir_inode file to be search in the directory
 */
void cat(char *arg, uint32_t curr_dir_inode);

#endif