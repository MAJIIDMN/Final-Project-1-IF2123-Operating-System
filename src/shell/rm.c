#include "header/shell/user-shell.h"
#include "header/shell/rm.h"

void rm(char* arg, uint32_t curr_dir_inode){

        bool is_file = false;

        struct EXT2DriverRequest new_dir = {
                .buf = (uint8_t*)0x0,
                .buffer_size = 0x0,
                .is_directory = true,
                .name =  arg,
                .name_len = strlen(arg),
                .parent_inode = curr_dir_inode
        };

        int8_t retcode;
        syscall(DELETE,(uint32_t)&new_dir,(uint32_t)&retcode,0x0);

        puts("rm: ",BIOS_YELLOW);
        puts(arg,BIOS_YELLOW);

        if(retcode == 0){
                puts(": successfully deleted",BIOS_YELLOW);
        }
        else if(retcode == 1){
                puts(": not found as a directory, trying as a file",BIOS_YELLOW);
                is_file = true;
        }
        else if(retcode == 2){
                puts(": directory is not empty",BIOS_YELLOW);
        }
        else if(retcode == 3){
                puts(": parent folder invalid",BIOS_YELLOW);
        }
        else{
                puts(": error unknown",BIOS_YELLOW);
        }
        putchar('\n',BIOS_YELLOW);

        if(is_file){
                new_dir.is_directory = false;

                int8_t retcode_file;
                syscall(DELETE,(uint32_t)&new_dir,(uint32_t)&retcode_file,0x0);

                puts("rm: ",BIOS_YELLOW);
                puts(arg,BIOS_YELLOW);

                if(retcode_file == 0){
                        puts(": successfully deleted",BIOS_YELLOW);
                }
                else if(retcode_file == 1){
                        puts(": file not found",BIOS_YELLOW);
                        is_file = true;
                }
                else if(retcode_file == 3){
                        puts(": parent folder invalid",BIOS_YELLOW);
                }
                else{
                        puts(": error unknown",BIOS_YELLOW);
                }
                putchar('\n',BIOS_YELLOW);
        }

};