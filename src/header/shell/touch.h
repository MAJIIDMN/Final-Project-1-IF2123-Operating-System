#ifndef TOUCH_H_
#define TOUCH_H_

#include "user-shell.h"

/**
 * @brief create an empty file in the current directory
 * @param arg filename to create
 * @param curr_dir_inode inode of current working directory
 */
void touch(char* arg, uint32_t curr_dir_inode);

#endif
