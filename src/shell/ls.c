#include "../header/shell/ls.h"

void ls(uint32_t curr_inode){
        
        struct BlockBuffer dir_entries[MAX_BB_SIZE];
        memset(&dir_entries,0x0,sizeof(dir_entries));

        char root_dir = '.';

        struct EXT2DriverRequest dir_req = {
                .buf = &dir_entries,
                .buffer_size = sizeof(dir_entries),
                .is_directory = true,
                .name = &root_dir,
                .name_len = 1,
                .parent_inode = curr_inode
        };

        int8_t retcode;

        syscall(READ_DIRECTORY,(uint32_t)&dir_req,(uint32_t)&retcode,0x0);

        if(retcode == 1){
                puts("ls: is not a directory (?)\n", BIOS_RED);
                return;
        }
        else if(retcode == 2){
                puts("ls: directory not found (?)\n", BIOS_RED);
                return;
        }
        else if(retcode == 3 || retcode == 4){
                puts("ls: parent folder invalid (?)\n", BIOS_RED);
                return;
        }
        else if(retcode == -1){
                puts("ls: directory table may be too large, use <insert alternative> instead\n", BIOS_RED);
                return;
        }

        uint8_t* dir_req_walker = (uint8_t*)&dir_entries;

        struct EXT2DirectoryEntry* entry = (struct EXT2DirectoryEntry*) dir_req_walker;
        
        char entry_name[255];

        while (entry->inode != 0)
        {       
                entry = (struct EXT2DirectoryEntry*) dir_req_walker;

                memset(entry_name,0x0,sizeof(entry_name));
                memcpy(entry_name,entry->name,entry->name_len);

                // Hide shell and clock files
                bool is_hidden = false;
                if ((entry->name_len == 5 && memcmp(entry_name, "shell", 5) == 0) ||
                    (entry->name_len == 5 && memcmp(entry_name, "clock", 5) == 0)) {
                        is_hidden = true;
                }

                if (!is_hidden) {
                        uint8_t color = 0;
                        if(entry->file_type ==  EXT2_FT_DIR){
                                color = BIOS_LIGHT_CYAN;
                        }
                        else if(entry->file_type == EXT2_FT_REG_FILE){
                                color = BIOS_LIGHT_MAGENTA;
                        }
                        else{
                                color = BIOS_WHITE;
                        }
                        puts(entry_name,color);
                        puts(" ",color);
                }

                dir_req_walker+=entry->rec_len;

        }

        putchar('\n',BIOS_WHITE);
        

};