#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "header/filesystem/ext2.h"
#include "header/driver/disk.h"
#include "header/stdlib/string.h"

// Global variable
uint8_t *image_storage;
uint8_t *file_buffer;

void read_blocks(void *ptr, uint32_t logical_block_address, uint8_t block_count) {
    for (int i = 0; i < block_count; i++) {
        memcpy(
            (uint8_t*) ptr + BLOCK_SIZE*i, 
            image_storage + BLOCK_SIZE*(logical_block_address+i), 
            BLOCK_SIZE
        );
    }
}

void write_blocks(const void *ptr, uint32_t logical_block_address, uint8_t block_count) {
    for (int i = 0; i < block_count; i++) {
        memcpy(
            image_storage + BLOCK_SIZE*(logical_block_address+i), 
            (uint8_t*) ptr + BLOCK_SIZE*i, 
            BLOCK_SIZE
        );
    }
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr, "inserter: ./inserter <file to insert> <parent cluster index> <storage>\n");
        exit(1);
    }

    bool is_replace = false;

    // Read storage into memory, requiring 4 MB memory
    image_storage = malloc(4*1024*1024);
    file_buffer   = malloc(4*1024*1024);
    FILE *fptr    = fopen(argv[3], "r");
    fread(image_storage, 4*1024*1024, 1, fptr);
    fclose(fptr);

    // Read target file, assuming file is less than 4 MiB
    FILE *fptr_target = fopen(argv[1], "r");
    size_t filesize   = 0;
    if (fptr_target == NULL)
        filesize = 0;
    else {
        fread(file_buffer, 4*1024*1024, 1, fptr_target);
        fseek(fptr_target, 0, SEEK_END);
        filesize = ftell(fptr_target);
        fclose(fptr_target);
    }

    printf("Filename : %s\n",  argv[1]);
    printf("Filesize : %ld bytes\n", filesize);

    // EXT2 operations
    initialize_filesystem_ext2();
    // create_ext2();
    char *name = argv[1];
    struct EXT2DriverRequest request;
    struct EXT2DriverRequest reqread;
    printf("Filename       : %s\n", name);

    uint32_t filename_length = 0;

    while(name[filename_length] != '\0') {
        filename_length++;
    }

    printf("Filename length: %d\n", filename_length);

    request.buf = file_buffer;
    request.buffer_size = filesize;
    request.name = name;
    request.name_len = filename_length;
    request.is_directory = false;
    sscanf(argv[2], "%u", &request.parent_inode);
    sscanf(argv[1], "%s", request.name);

    reqread = request;

    uint8_t* read_buffer = malloc(4*1024*1024);

    printf("the parent inode before read: %d\n",reqread.parent_inode);
    reqread.buf = read_buffer;
    int retcode = read(&reqread);

    printf("the retcode after read: %d\n",retcode);

    if (retcode == 0 || !memcmp(request.name,"shell",5)  || !memcmp(request.name,"clock",5))
    {
        bool same = true;
        for (uint32_t i = 0; i < filesize; i++)
        {
            if (read_buffer[i] != file_buffer[i])
            {

                // printf("at i: %d\n",i);
                // printf("read_buffer[i]: %c %02x\n",read_buffer[i],read_buffer[i]);
                // printf("file_buffer[i]: %c %02x\n",file_buffer[i],file_buffer[i]);
                // if(i > 0){
                //     printf("read_buffer[i-1]: %c\n",read_buffer[i-1]);
                //     printf("file_buffer[i-1]: %c\n",file_buffer[i-1]);
                // }
                printf("not same\n");

                // printf("read_buffer before: \n");
                // for(int k = i-100; k <= i; k++){
                //     printf("%02x",read_buffer[k]);
                // }
                // printf("\n");
                // printf("file_buffer before: \n");
                // for(int k = i-100; k <= i; k++){
                //     printf("%02x",file_buffer[k]);
                // }
                // printf("\n");
                // printf("read_buffer after: \n");
                // for(int k = i+512; k <= i + 512 + 100; k++){
                //     printf("%02x",read_buffer[k]);
                // }
                // printf("\n");
                // printf("file_buffer after: \n");
                // for(int k = i+512; k <= i + 512 + 100; k++){
                //     printf("%02x",file_buffer[k]);
                // }
                // printf("\n");

                // for(int i = 0; i < strlen(read_buffer); i++){
                //     printf("%c",read_buffer[i]);
                // }

                is_replace = true;
                same = false;
                break;
            }
        }
        if (same)
        {
            printf("same\n");
        }
    }

    printf("parent inode index: %d\n",request.parent_inode);

    retcode = write(&request);
    printf("retcode after write: %d\n",retcode);
    if (retcode == 1 && is_replace)
    {
        printf("deleting...\n");
        retcode = delete (request);
        printf("writing...\n");
        retcode = write(&request);
        printf("completed replacement!\n");
    }
    if (retcode == 0)
        puts("Write success");
    else if (retcode == 1)
        puts("Error: File/folder name already exist");
    else if (retcode == 2)
        puts("Error: Invalid parent node index");
    else
        puts("Error: Unknown error");

    // Write image in memory into original, overwrite them
    fptr = fopen(argv[3], "w");
    fwrite(image_storage, 4 * 1024 * 1024, 1, fptr);
    fclose(fptr);

    return 0;
}