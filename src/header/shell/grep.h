#ifndef GREP_H_
#define GREP_H_

#include "user-shell.h"

/**
 * @brief simple grep implementation
 * @param pattern string to search for
 * @param filename target file to search in
 * @param curr_dir_inode current directory inode
 */
void grep(char* pattern, char* filename, uint32_t curr_dir_inode);

#endif
