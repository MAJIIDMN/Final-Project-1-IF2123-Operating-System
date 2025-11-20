#ifndef CP_H_
#define CP_H_

#include "user-shell.h"

/**
 * @brief linux-like copy file
 * the arguments does infact not support relative pathing
 * @param arg1 file to copy, directory currently not supported
 * @param arg2 path to be copied, no relative pathing so it's either current, parent, or arg2 directory
 * or it can be just a new file name with the same content
 */
void cp(char* arg1, char* arg2, uint32_t curr_dir_inode);

#endif