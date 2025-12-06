#ifndef FIND_H_
#define FIND_H_

// 256 * sizeof(int) = 1024 => 1 KB
#define MAX_QUEUE 256
#define ROOT_INODE 2

#include "user-shell.h"
#include "../stdlib/stdtype.h"

// circular queue for inodes
struct InodeQueue{
        uint32_t list[MAX_QUEUE];
        uint32_t found_inodes[MAX_QUEUE];
        int head;
        int tail;
        int Neff;
        int Neff_inodes;
};

/**
 * @brief initialize inode queue 
 * @param iq the inode queue to initialize
 */
void initQueue(struct InodeQueue* iq);

/**
 * @brief enqueue element to inode queue
 * @param iq the inode queue to be enqueued
 * @param inode the value to be enqueued
 */
void enqueue(struct InodeQueue* iq, uint32_t inode);

/**
 * @brief dequeue element to inode queue
 * @param iq the inode queue to be dequeued
 * @return the value that's dequeued
 */
uint32_t dequeue(struct InodeQueue* iq);

/**
 * @brief linux like find function
 * @param arg file to be find
 */
void find(char* arg);

/**
 * @brief check if inode is already expanded in queue
 * @param iq inode queue to check
 * @param check_inode inode to be checked
 */
bool isInodeChecked(struct InodeQueue* iq, uint32_t check_inode);

#endif