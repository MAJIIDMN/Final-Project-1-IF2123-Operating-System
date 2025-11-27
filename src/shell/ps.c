#include "../header/shell/ps.h"
#include "../header/shell/shell-utils.h"

char* getStateString(enum PROCESS_STATE state) {
        switch (state) {
            case INACTIVE: return "Inactive";
            case RUNNING: return "Running";
            case WAITING: return "Waiting";
            default: return "Unknown";
        }
}

void ps(){
        
        struct ProcessMetadata process_list[PROCESS_COUNT_MAX];
        int process_count;
        syscall(PS,(uint32_t)&process_list,(uint32_t)&process_count,0x0);

        puts("========== START OF PROCESS LIST ==========\n", BIOS_YELLOW);

        for(int i = 0; i < process_count; i++){
                puts("PID: ",BIOS_YELLOW);
                convert_and_print_pid(process_list[i].pid);
                putchar('\n',BIOS_WHITE);

                puts("Name: ",BIOS_YELLOW);
                puts(process_list[i].name,BIOS_YELLOW);
                putchar('\n',BIOS_WHITE);

                puts("State: ",BIOS_YELLOW);
                getStateString(process_list[i].state);
                putchar('\n',BIOS_WHITE);
        }
        puts("============ END OF PROCESS LIST ==========\n", BIOS_YELLOW);
};