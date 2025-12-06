#include "../header/shell/shell-utils.h"

int8_t findProcess(char* arg){
        
        struct BlockBuffer root_table[MAX_BB_SIZE];

        struct EXT2DriverRequest root_req = {
                .buf = &root_table,
                .buffer_size = BLOCK_SIZE * MAX_BB_SIZE,
                .is_directory = true,
                .name = ".",
                .name_len = 1,
                .parent_inode = 2,
        };

        int8_t retcode;
        syscall(READ_DIRECTORY,(uint32_t)&root_req,(uint32_t)&retcode,0x0);

        if(retcode!=0){
                return -1;
        }

        uint8_t* dir_req_walker = (uint8_t*)&root_table;
        struct EXT2DirectoryEntry* entry = (struct EXT2DirectoryEntry*) dir_req_walker;

        while (entry->inode != 0)
        {       
                entry = (struct EXT2DirectoryEntry*) dir_req_walker;

                if(memcmp(entry->name,arg,strlen(arg)) == 0){
                        return 0; 
                }

                dir_req_walker+=entry->rec_len;

        }

        return -1;

}

int8_t findRunningProcess(char* arg){

        int retcode = 0;
        syscall(CHECK_PROCESS_RUN,(uint32_t)arg,(uint32_t)&retcode,0x0);

        return retcode;

}

void convert_and_print_pid(int pid) {
        char pid_str[3];
    
        if (pid < 0 || pid > 99) {
            return;
        }
    
        pid_str[0] = (pid / 10) + '0';  
        pid_str[1] = (pid % 10) + '0';
        pid_str[2] = '\0';
    
        puts(pid_str, BIOS_LIGHT_RED);
}

void puts(char* buffer, uint8_t color){
        syscall(PUTS,(uint32_t)buffer,(uint32_t)strlen(buffer),(uint32_t)color);
}

void putchar(char buffer, uint8_t color){
        syscall(PUT,(uint32_t)buffer,(uint32_t)color,0x0);
}