#include "header/shell/exec.h"
#include "../header/shell/shell-utils.h"

void exec(char *arg){
        if(arg == NULL){
                puts("exec: argument required", BIOS_RED); 
                putchar('\n',BIOS_WHITE);
                return;
        }

        if(findProcess(arg) == -1){
                puts("exec: process not found cro", BIOS_RED);
                putchar('\n',BIOS_WHITE);
                return;
        }

        struct ProcessMetadata process_list[PROCESS_COUNT_MAX];
        int process_count;

        syscall(PS,(uint32_t)&process_list,(uint32_t)&process_count,0x0);

        for(int i = 0; i < process_count; i++){
                if(memcmp(arg, process_list[i].name, strlen(arg)) == 0){
                        puts("exec: gurt process is running yo\n", BIOS_RED);
                        return;
                }
        }

        int retcode;

        struct EXT2DriverRequest program_req = {
                .buf = (uint8_t*) 0,
                .buffer_size = 0x100000,
                .is_directory = false,
                .name_len = strlen(arg),
                .name = arg,
                .parent_inode = 2
        };

        syscall(EXEC,(uint32_t)&program_req, (uint32_t)&retcode, 0);

        if(retcode == 0){
                puts("exec: ", BIOS_YELLOW);
                puts(program_req.name, BIOS_LIGHT_RED);
                puts(" is succesfully gurting!\n", BIOS_YELLOW);
        }
        else if(retcode == 4){
                puts("exec: ts nt an exe cro sygau\n", BIOS_RED);
        }
        else{
                puts("exec: something wrong happened\n", BIOS_RED);
        }

}