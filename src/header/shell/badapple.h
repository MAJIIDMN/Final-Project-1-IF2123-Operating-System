#ifndef BADAPPLE_H_
#define BADAPPLE_H_

#define FILE_SIZE 1400000
#define FRAME_SIZE 12*41
#define CYCLES_PER_MS 10000

#include "user-shell.h"

/**
 * @brief plays the file badapple in the root directory
 * @warning the badapple file is very specific, check other for the file and put it in bin
 */
void badapple();

#endif