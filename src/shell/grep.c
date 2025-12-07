#include "../header/shell/grep.h"

static bool contains_pattern(const char* line, uint32_t line_len, const char* pattern, uint32_t pat_len) {
        if (pat_len == 0 || line_len < pat_len) {
                return pat_len == 0;
        }

        for (uint32_t i = 0; i + pat_len <= line_len; i++) {
                bool match = true;
                for (uint32_t j = 0; j < pat_len; j++) {
                        if (line[i + j] != pattern[j]) {
                                match = false;
                                break;
                        }
                }
                if (match) {
                        return true;
                }
        }

        return false;
}

void grep(char* pattern, char* filename, uint32_t curr_dir_inode){
        
        if(pattern == NULL || filename == NULL){
                puts("grep: Invalid Argument", BIOS_RED); 
                putchar('\n', BIOS_WHITE);
                puts("grep: grep <pattern> <file_name>", BIOS_LIGHT_BLUE);
                putchar('\n', BIOS_WHITE);
                return;
        }

        uint32_t pattern_len = strlen(pattern);
        if(pattern_len == 0){
                puts("grep: pattern must not be empty", BIOS_RED);
                putchar('\n', BIOS_WHITE);
                return;
        }

        struct BlockBuffer buf[MAX_BB_SIZE];
        memset(&buf,0x0,sizeof(buf));

        struct EXT2DriverRequest request = {
                .buf = &buf,
                .buffer_size = sizeof(buf),
                .name = filename,
                .name_len = strlen(filename),
                .parent_inode = curr_dir_inode,
                .is_directory = false,
        };

        int8_t retcode;

        syscall(READ,(uint32_t)&request,(uint32_t)&retcode,0x0);

        if(retcode == 1){
                puts("grep: ", BIOS_RED); 
                puts(filename, BIOS_RED);
                puts(": is an invalid file type", BIOS_RED);
                putchar('\n', BIOS_WHITE);
                return;
        }
        else if(retcode == 2){
                puts("grep: ", BIOS_RED); 
                puts(filename, BIOS_RED);
                puts(": file size too large", BIOS_RED);
                putchar('\n', BIOS_WHITE);
                return;
        }
        else if(retcode == 3 || retcode == 4){
                puts("grep: ", BIOS_RED); 
                puts(filename, BIOS_RED);
                puts(": file not found", BIOS_RED);
                putchar('\n', BIOS_WHITE);
                return;
        }

        ((char*)buf)[sizeof(buf) - 1] = '\0';

        char* data = (char*)buf;
        uint32_t max_len = sizeof(buf);
        bool found = false;

        for(uint32_t i = 0; i < max_len;){
                uint32_t line_start = i;

                while(i < max_len && data[i] != '\n' && data[i] != '\0'){
                        i++;
                }

                uint32_t line_len = i - line_start;

                if(line_len > 0 && contains_pattern(&data[line_start], line_len, pattern, pattern_len)){
                        char saved = data[i];
                        data[i] = '\0';
                        puts(&data[line_start], BIOS_LIGHT_RED);
                        putchar('\n', BIOS_WHITE);
                        data[i] = saved;
                        found = true;
                }

                if(i >= max_len || data[i] == '\0'){
                        break;
                }

                i++; // skip '\n'
        }

        if(!found){
                puts("grep: pattern not found", BIOS_YELLOW);
                putchar('\n', BIOS_WHITE);
        }
}
