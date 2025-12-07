#include "../header/shell/mkdir.h"

void mkdir(char* arg, uint32_t curr_dir_inode){
        
        if(arg == NULL || strlen(arg) == 0){
                puts("mkdir: invalid directory name\n",BIOS_RED);
                return;
        }

        uint32_t parent_inode = curr_dir_inode;
        char* segment = my_strtok(arg, '/');

        while(segment != NULL){

                // skip empty segments from repeated or trailing slashes
                if(strlen(segment) == 0){
                        segment = my_strtok(NULL, '/');
                        continue;
                }

                struct BlockBuffer dir_entries[MAX_BB_SIZE];
                memset(&dir_entries,0x0,sizeof(dir_entries));

                struct EXT2DriverRequest dir_req = {
                        .buf = &dir_entries,
                        .buffer_size = sizeof(dir_entries),
                        .is_directory = true,
                        .name = segment,
                        .name_len = strlen(segment),
                        .parent_inode = parent_inode
                };

                int8_t dir_retcode;
                syscall(READ_DIRECTORY,(uint32_t)&dir_req,(uint32_t)&dir_retcode,0x0);

                if(dir_retcode == 1){
                        puts("mkdir: path component exists but is not a directory\n",BIOS_RED);
                        return;
                }
                else if(dir_retcode == 2){
                        // create missing directory
                        struct EXT2DriverRequest new_dir = {
                                .buf = (uint8_t*)0x0,
                                .buffer_size = 0x0,
                                .is_directory = true,
                                .name =  segment,
                                .name_len = strlen(segment),
                                .parent_inode = parent_inode
                        };

                        int8_t retcode;
                        syscall(WRITE,(uint32_t)&new_dir,(uint32_t)&retcode,0x0);

                        if(retcode == 2){
                                puts("mkdir: parent folder invalid\n",BIOS_RED);
                                return;
                        }
                        else if(retcode != 0 && retcode != 1){
                                puts("mkdir: failed creating directory\n",BIOS_RED);
                                return;
                        }

                        // reload directory table after creation
                        memset(&dir_entries,0x0,sizeof(dir_entries));
                        syscall(READ_DIRECTORY,(uint32_t)&dir_req,(uint32_t)&dir_retcode,0x0);
                        if(dir_retcode != 0){
                                puts("mkdir: failed reading created directory\n",BIOS_RED);
                                return;
                        }
                }
                else if(dir_retcode == 3 || dir_retcode == 4){
                        puts("mkdir: parent folder invalid\n",BIOS_RED);
                        return;
                }
                else if(dir_retcode == -1){
                        puts("mkdir: directory table too large\n",BIOS_RED);
                        return;
                }

                // advance parent_inode to the newly ensured directory ('.' entry)
                uint8_t* dir_req_walker = (uint8_t*)&dir_entries;
                struct EXT2DirectoryEntry* entry = (struct EXT2DirectoryEntry*) dir_req_walker;
                uint8_t to_find = '.';

                while(entry->inode != 0)
                {       
                        entry = (struct EXT2DirectoryEntry*) dir_req_walker;

                        if(memcmp(entry->name, &to_find,1) == 0){
                                parent_inode = entry->inode; 
                                break;
                        }

                        dir_req_walker+=entry->rec_len;

                }

                segment = my_strtok(NULL, '/');
        }
};
