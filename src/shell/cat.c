#include "../header/shell/cat.h"

void cat(char *arg, uint32_t curr_dir_inode){
        
        if(arg == NULL){
                puts("cat: Invalid Argument", BIOS_RED); 
                putchar('\n', BIOS_WHITE);
                puts("cat: cat <file_name>", BIOS_LIGHT_BLUE);
                putchar('\n', BIOS_WHITE);
                return;
        }

        uint32_t arg_len = strlen(arg);
        char entry_name[256];
        memcpy(entry_name,arg,arg_len);
        entry_name[arg_len] = '\0';

        struct BlockBuffer buf[MAX_BB_SIZE];
        memset(&buf,0x0,sizeof(buf));

        struct EXT2DriverRequest request = {
                .buf = &buf,
                .buffer_size = sizeof(buf),
                .name = entry_name,
                .name_len = arg_len,
                .parent_inode = curr_dir_inode,
                .is_directory = false,
        };

        int8_t retcode;

        syscall(READ,(uint32_t)&request,(uint32_t)&retcode,0x0);

        if(retcode == 0){
                *((char*)&buf + sizeof(buf)) = '\0';
                puts((char*)buf,BIOS_LIGHT_RED);
        }
        else if(retcode == 1){
                puts("cat: ", BIOS_RED); 
                puts(arg, BIOS_RED);
                puts(": is an invalid file type", BIOS_RED);
        }
        else if(retcode == 2){
                puts("cat: ", BIOS_RED); 
                puts(arg, BIOS_RED);
                puts(": file size too large", BIOS_RED);
        }
        else if(retcode == 3 || retcode == 4){
                puts("cat: ", BIOS_RED); 
                puts(arg, BIOS_RED);
                puts(": file not found", BIOS_RED);
        }
        putchar('\n', BIOS_WHITE);
}