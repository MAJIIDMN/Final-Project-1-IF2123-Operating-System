#ifndef SHELL_UTILS_H
#define SHELL_UTILS_H

#include "user-shell.h"

/**
 * @brief finds process in the root directory
 * @param arg process name to search in root directory
 */
int8_t findProcess(char* arg);

/**
 * @brief finds current running process in the PCB list
 * @param arg process name runnning
 * @return 1 if found, 0 if not found
 */
int8_t findRunningProcess(char* arg);

void convert_and_print_pid(int pid);

/**
 * @brief syscall to framebuffer puts
 */
void puts(char* buffer, uint8_t color);

/**
 * @brief syscall to framebuffer putchar
 */
void putchar(char buffer,uint8_t color);

#endif