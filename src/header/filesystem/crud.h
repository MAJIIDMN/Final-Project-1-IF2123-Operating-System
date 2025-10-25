#ifndef CRUD_H
#define CRUD_H

#include <stdint.h>

// Main function to initialize and run the CRUD shell
void init_crud_shell(int *row, int *col);
void handle_shell_input(char c, int *row, int *col);

#endif