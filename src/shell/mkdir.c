#include "../header/shell/mkdir.h"

void mkdir(char* arg, uint32_t curr_dir_inode){
        
        if(memcmp(arg," ",strlen(arg)) == 0){
                puts("mkdir: invalid directory name\n",BIOS_RED);
                return;
        }

        struct EXT2DriverRequest new_dir = {
                .buf = (uint8_t*)0x0,
                .buffer_size = 0x0,
                .is_directory = true,
                .name =  arg,
                .name_len = strlen(arg),
                .parent_inode = curr_dir_inode
        };

        int8_t retcode;
        syscall(WRITE,(uint32_t)&new_dir,(uint32_t)&retcode,0x0);
};