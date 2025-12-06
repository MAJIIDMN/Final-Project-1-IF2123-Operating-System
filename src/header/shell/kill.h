#ifndef KILL_H_
#define KILL_H_

#include "user-shell.h"
#include "../process/scheduler.h"

/**
 * @brief kill a program IN ROOT FOLDER ONLY
 * you may be able to access it in different directories, but the program must stay in the root directory
 * @param arg the program to kill
 * TODO: relative pathing in arg
 */
void kill(char* arg);

#endif