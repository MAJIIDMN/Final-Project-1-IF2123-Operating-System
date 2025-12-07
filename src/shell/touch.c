#include "../header/shell/touch.h"

void touch(char* arg, uint32_t curr_dir_inode){

        if(arg == NULL || strlen(arg) == 0){
                puts("touch: Invalid Argument", BIOS_RED); 
                putchar('\n', BIOS_WHITE);
                puts("touch: touch <file_name>", BIOS_LIGHT_BLUE);
                putchar('\n', BIOS_WHITE);
                return;
        }

        uint32_t arg_len = strlen(arg);
        if(arg_len >= PROMPT_SIZE){
                puts("touch: path too long", BIOS_RED);
                putchar('\n', BIOS_WHITE);
                return;
        }

        char path_buf[PROMPT_SIZE];
        memcpy(path_buf, arg, arg_len);
        path_buf[arg_len] = '\0';

        uint32_t parent_inode = curr_dir_inode;
        uint32_t idx = 0;
        char* filename = NULL;

        while(idx < arg_len){

                // skip leading / and repeated slashes
                while(idx < arg_len && path_buf[idx] == '/'){
                        idx++;
                }

                if(idx >= arg_len){
                        break;
                }

                uint32_t start = idx;
                while(idx < arg_len && path_buf[idx] != '/'){
                        idx++;
                }

                bool is_last = (idx >= arg_len);
                char saved = path_buf[idx];
                path_buf[idx] = '\0';
                char* segment = &path_buf[start];

                if(is_last){
                        filename = segment;
                        break;
                }

                // ensure intermediate directory exists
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
                        puts("touch: path component exists but is not a directory", BIOS_RED);
                        putchar('\n', BIOS_WHITE);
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

                        int8_t mk_ret;
                        syscall(WRITE,(uint32_t)&new_dir,(uint32_t)&mk_ret,0x0);

                        if(mk_ret == 2){
                                puts("touch: parent folder invalid", BIOS_RED);
                                putchar('\n', BIOS_WHITE);
                                return;
                        }
                        else if(mk_ret != 0 && mk_ret != 1){
                                puts("touch: failed creating directory", BIOS_RED);
                                putchar('\n', BIOS_WHITE);
                                return;
                        }

                        memset(&dir_entries,0x0,sizeof(dir_entries));
                        syscall(READ_DIRECTORY,(uint32_t)&dir_req,(uint32_t)&dir_retcode,0x0);
                        if(dir_retcode != 0){
                                puts("touch: failed reading created directory", BIOS_RED);
                                putchar('\n', BIOS_WHITE);
                                return;
                        }
                }
                else if(dir_retcode == 3 || dir_retcode == 4){
                        puts("touch: parent folder invalid", BIOS_RED);
                        putchar('\n', BIOS_WHITE);
                        return;
                }
                else if(dir_retcode == -1){
                        puts("touch: directory table too large", BIOS_RED);
                        putchar('\n', BIOS_WHITE);
                        return;
                }

                // step into the directory ('.' entry)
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

                path_buf[idx] = saved; // restore delimiter
                idx++; // skip '/'
        }

        if(filename == NULL || strlen(filename) == 0){
                puts("touch: invalid file name", BIOS_RED);
                putchar('\n', BIOS_WHITE);
                return;
        }

        struct EXT2DriverRequest new_file = {
                .buf = (uint8_t*)0x0,
                .buffer_size = 0x0,
                .is_directory = false,
                .name =  filename,
                .name_len = strlen(filename),
                .parent_inode = parent_inode
        };

        int8_t retcode;
        syscall(WRITE,(uint32_t)&new_file,(uint32_t)&retcode,0x0);

        puts("touch: ", BIOS_YELLOW);
        puts(filename, BIOS_YELLOW);

        if(retcode == 0){
                puts(": created", BIOS_YELLOW);
        }
        else if(retcode == 1){
                puts(": already exists", BIOS_YELLOW);
        }
        else if(retcode == 2){
                puts(": parent folder invalid", BIOS_YELLOW);
        }
        else{
                puts(": error unknown", BIOS_YELLOW);
        }
        putchar('\n', BIOS_WHITE);
};
