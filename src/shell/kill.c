#include "header/shell/kill.h"
#include "../header/shell/shell-utils.h"

void kill(char *arg){
        if(arg == NULL){
                puts("kill: argument required", BIOS_RED); 
                putchar('\n',BIOS_WHITE);
                return;
        }

        if(findProcess(arg) == -1 || !findRunningProcess(arg)){
                puts("kill: process not found cro", BIOS_RED);
                putchar('\n',BIOS_WHITE);
                return;
        }

        struct ProcessMetadata process_list[PROCESS_COUNT_MAX];
        int process_count;

        uint32_t pid;

        syscall(PS,(uint32_t)&process_list,(uint32_t)&process_count,0x0);

        for(int i = 0; i < process_count; i++){
                if(memcmp(arg, process_list[i].name, strlen(arg)) == 0){
                        pid = process_list[i].pid;
                }
        }

        int retcode;

        syscall(KILL,(uint32_t)&pid, (uint32_t)&retcode, 0);

        if(retcode == 0){
                puts("kill: PID ", BIOS_YELLOW);
                convert_and_print_pid(pid);
                puts(" succesfully gurted!\n", BIOS_YELLOW);
        }
        else {
                puts("kill: Process", BIOS_RED);
                convert_and_print_pid(pid);
                puts(" not found cro\n", BIOS_RED);
        }

}