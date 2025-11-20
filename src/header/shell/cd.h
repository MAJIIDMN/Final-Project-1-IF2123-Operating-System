#ifndef CD_H_
#define CD_H_
#include "header/shell/user-shell.h"

/**
 * @brief linux cd
 * @param arg directory to move into
 * @param curr_inode pointer to shell_state curr_inode
 * @param parent_inode pointer to shell_state parent_inode
 */
void cd(char* arg, uint32_t* curr_inode, uint32_t* parent_inode);

#endif