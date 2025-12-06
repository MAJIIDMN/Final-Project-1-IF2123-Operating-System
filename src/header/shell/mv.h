#ifndef MV_H_
#define MV_H_

#include "user-shell.h"

/**
 * @brief linux-like move file
 * the arguments does infact not support relative pathing
 * @param arg1 file to move, directory currently not supported
 * @param arg2 path to be moved, no relative pathing so it's either current, parent, or arg2 directory
 * or it can be just a new file name with the same content
 */
void mv(char* arg1, char* arg2, uint32_t curr_dir_inode);

#endif