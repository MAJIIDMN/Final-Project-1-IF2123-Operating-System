#include "../header/shell/cp.h"


void cp(char* arg1, char* arg2, uint32_t curr_dir_inode){
        
        struct BlockBuffer data[MAX_BB_SIZE];
        memset(&data,0x0,sizeof(data));

        struct EXT2DriverRequest data_req = {
                .buf = &data,
                .buffer_size = sizeof(data),
                .is_directory = false,
                .name = arg1,
                .name_len = strlen(arg1),
                .parent_inode = curr_dir_inode
        };

        int8_t retcode1;

        syscall(READ,(uint32_t)&data_req,(uint32_t)&retcode1,0x0);

        if(retcode1 == 1){
                puts("cp: arg1 is not a file \n", BIOS_RED);
                return;
        }
        else if(retcode1 == 2){
                puts("cp: arg1 is too large to be copied \n", BIOS_RED);
                return;
        }
        else if(retcode1 == 3){
                puts("cp: arg1 is not found \n", BIOS_RED);
                return;
        }
        else if(retcode1 == 4){
                puts("cp: are you even in a parent folder\n", BIOS_RED);
                return;
        }

        struct BlockBuffer dir_entries[MAX_BB_SIZE];
        memset(&dir_entries,0x0,sizeof(dir_entries));

        struct EXT2DriverRequest dir_req = {
                .buf = &dir_entries,
                .buffer_size = sizeof(dir_entries),
                .is_directory = true,
                .name = arg2,
                .name_len = strlen(arg2),
                .parent_inode = curr_dir_inode
        };

        int8_t retcode2;

        syscall(READ_DIRECTORY,(uint32_t)&dir_req,(uint32_t)&retcode2,0x0);

        if(retcode2 == 1 || retcode2 == 2){
                puts("cp: arg2 is not a directory... copying file to arg2\n", BIOS_YELLOW);
                data_req.name = arg2;
                data_req.name_len = strlen(arg2);
        }
        else if(retcode2 == 3 || retcode2 == 4){
                puts("cp: arg2 parent folder invalid \n", BIOS_RED);
                return;
        }
        else if(retcode2 == -1){
                puts("cp: arg2 directory table may be too large, use <insert alternative> instead\n", BIOS_RED);
                return;
        }

        uint8_t* dir_req_walker = (uint8_t*)&dir_entries;
        struct EXT2DirectoryEntry* entry = (struct EXT2DirectoryEntry*) dir_req_walker;

        uint8_t to_find = '.';

        if(retcode2 == 1 || retcode2 == 2){
                data_req.parent_inode = curr_dir_inode;
        }

        else if(retcode2 == 0){
                uint32_t temp_inode = 0;

                while (entry->inode != 0)
                {       
                        entry = (struct EXT2DirectoryEntry*) dir_req_walker;

                        if(memcmp(entry->name, &to_find,1) == 0){
                                temp_inode = entry->inode; 
                                break;
                        }

                        dir_req_walker+=entry->rec_len;

                }

                data_req.parent_inode = temp_inode;
        }

        int8_t retcode3;

        syscall(WRITE,(uint32_t)&data_req,(uint32_t)&retcode3,0x0);

        if(retcode3 == 1){
                puts("cp: file already exists \n", BIOS_RED);
                return;
        }
        else if(retcode3 == 2){
                puts("cp: invalid parent directory (?) \n", BIOS_RED);
                return;
        }
        else if(retcode2 == -1){
                puts("cp: invalid write (?)\n", BIOS_RED);
                return;
        }
        else if(retcode3 == 0){
                puts("cp: success\n", BIOS_YELLOW);
        }

};