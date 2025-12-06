#include "../header/shell/cd.h"

void cd(char* arg, uint32_t* curr_inode, uint32_t* parent_inode){

        // this might require rewrites in the future
        // for now this is just an ls but getting the "." entry from the dir table lol

        struct BlockBuffer dir_entries[MAX_BB_SIZE];
        memset(&dir_entries,0x0,sizeof(dir_entries));

        struct EXT2DriverRequest dir_req = {
                .buf = &dir_entries,
                .buffer_size = sizeof(dir_entries),
                .is_directory = true,
                .name = arg,
                .name_len = strlen(arg),
                .parent_inode = *curr_inode
        };

        int8_t retcode;

        syscall(READ_DIRECTORY,(uint32_t)&dir_req,(uint32_t)&retcode,0x0);

        if(retcode == 1){
                puts("cd: is not a directory \n", BIOS_RED);
                return;
        }
        else if(retcode == 2){
                puts("cd: directory not found \n", BIOS_RED);
                return;
        }
        else if(retcode == 3 || retcode == 4){
                puts("cd: parent folder invalid \n", BIOS_RED);
                return;
        }
        else if(retcode == -1){
                puts("cd: directory table may be too large, use <insert alternative> instead\n", BIOS_RED);
                return;
        }

        uint8_t* dir_req_walker = (uint8_t*)&dir_entries;
        struct EXT2DirectoryEntry* entry = (struct EXT2DirectoryEntry*) dir_req_walker;

        uint8_t to_find = '.';
        char* parent_to_find = "..";

        while (entry->inode != 0)
        {       
                entry = (struct EXT2DirectoryEntry*) dir_req_walker;

                if(memcmp(entry->name,parent_to_find,2) == 0){
                        *parent_inode = entry->inode;
                        break;
                }
                else if(memcmp(entry->name, &to_find,1) == 0){
                        *curr_inode = entry->inode; 
                }

                dir_req_walker+=entry->rec_len;

        }


};