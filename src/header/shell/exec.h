#ifndef EXEC_H_
#define EXEC_H_

#include "user-shell.h"
#include "../process/scheduler.h"

/**
 * @brief execute a program IN ROOT FOLDER ONLY
 * you may be able to access it in different directories, but the program must stay in the root directory
 * @param arg the program to execute
 * TODO: relative pathing in arg
 */
void exec(char* arg);

#endif