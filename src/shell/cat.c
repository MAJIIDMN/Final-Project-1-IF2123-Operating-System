#include "../header/shell/cat.h"

static uint32_t read_line_into(char* out_buf, uint32_t max_len){
        char end_of_buffer = '\0';
        uint32_t line_len = 0;
        char buf[PROMPT_SIZE];

        while(1){
                syscall(GET_PROMPT,(uint32_t)&end_of_buffer,(uint32_t)&line_len,(uint32_t)buf);

                if(end_of_buffer == '\n'){
                        if(line_len > 0){
                                line_len-=1; // drop '\n'
                        }
                        break;
                }
        }

        if(line_len >= max_len){
                line_len = max_len-1;
        }

        memcpy(out_buf,buf,line_len);
        out_buf[line_len] = '\0';
        return line_len;
}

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

void cat_write(char *path, uint32_t curr_dir_inode){

        if(path == NULL || strlen(path) == 0){
                puts("cat: Invalid Argument", BIOS_RED); 
                putchar('\n', BIOS_WHITE);
                puts("cat: cat > <path> (end input with EOF on its own line)", BIOS_LIGHT_BLUE);
                putchar('\n', BIOS_WHITE);
                return;
        }

        uint32_t path_len = strlen(path);
        if(path_len >= PROMPT_SIZE){
                puts("cat: path too long", BIOS_RED);
                putchar('\n', BIOS_WHITE);
                return;
        }

        char path_buf[PROMPT_SIZE];
        memcpy(path_buf, path, path_len);
        path_buf[path_len] = '\0';

        uint32_t parent_inode = curr_dir_inode;
        uint32_t idx = 0;
        char* filename = NULL;

        while(idx < path_len){

                        while(idx < path_len && path_buf[idx] == '/'){
                                idx++;
                        }

                        if(idx >= path_len){
                                break;
                        }

                        uint32_t start = idx;
                        while(idx < path_len && path_buf[idx] != '/'){
                                idx++;
                        }

                        bool is_last = (idx >= path_len);
                        char saved = path_buf[idx];
                        path_buf[idx] = '\0';
                        char* segment = &path_buf[start];

                        if(is_last){
                                filename = segment;
                                break;
                        }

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
                                puts("cat: path component exists but is not a directory", BIOS_RED);
                                putchar('\n', BIOS_WHITE);
                                return;
                        }
                        else if(dir_retcode == 2){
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
                                        puts("cat: parent folder invalid", BIOS_RED);
                                        putchar('\n', BIOS_WHITE);
                                        return;
                                }
                                else if(mk_ret != 0 && mk_ret != 1){
                                        puts("cat: failed creating directory", BIOS_RED);
                                        putchar('\n', BIOS_WHITE);
                                        return;
                                }

                                memset(&dir_entries,0x0,sizeof(dir_entries));
                                syscall(READ_DIRECTORY,(uint32_t)&dir_req,(uint32_t)&dir_retcode,0x0);
                                if(dir_retcode != 0){
                                        puts("cat: failed reading created directory", BIOS_RED);
                                        putchar('\n', BIOS_WHITE);
                                        return;
                                }
                        }
                        else if(dir_retcode == 3 || dir_retcode == 4){
                                puts("cat: parent folder invalid", BIOS_RED);
                                putchar('\n', BIOS_WHITE);
                                return;
                        }
                        else if(dir_retcode == -1){
                                puts("cat: directory table too large", BIOS_RED);
                                putchar('\n', BIOS_WHITE);
                                return;
                        }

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

                        path_buf[idx] = saved;
                        idx++;
        }

        if(filename == NULL || strlen(filename) == 0){
                        puts("cat: invalid file name", BIOS_RED);
                        putchar('\n', BIOS_WHITE);
                        return;
        }

        char data_buf[BLOCK_SIZE * MAX_BB_SIZE];
        memset(data_buf,0x0,sizeof(data_buf));
        uint32_t written = 0;

        puts("cat: enter text, end with a line containing only EOF", BIOS_LIGHT_BLUE);
        putchar('\n', BIOS_WHITE);

        while(1){
                char line[PROMPT_SIZE];
                uint32_t len = read_line_into(line, sizeof(line));

                if(len == 3 && memcmp(line,"EOF",3) == 0){
                        break;
                }

                uint32_t to_copy = len;
                uint32_t space_left = sizeof(data_buf) - written;

                if(space_left <= 1){
                        puts("cat: buffer full, truncating", BIOS_RED);
                        putchar('\n', BIOS_WHITE);
                        break;
                }

                if(to_copy > space_left - 1){
                        to_copy = space_left - 1;
                        puts("cat: buffer full, truncating", BIOS_RED);
                        putchar('\n', BIOS_WHITE);
                }


                memcpy(&data_buf[written], line, to_copy);
                written += to_copy;

                if(written < sizeof(data_buf)){
                        data_buf[written] = '\n';
                        written++;
                }else{
                        puts("cat: buffer full, truncating", BIOS_RED);
                        putchar('\n', BIOS_WHITE);
                        break;
                }
        }

        struct EXT2DriverRequest new_file = {
                .buf = data_buf,
                .buffer_size = written,
                .is_directory = false,
                .name =  filename,
                .name_len = strlen(filename),
                .parent_inode = parent_inode
        };

        int8_t retcode;
        syscall(WRITE,(uint32_t)&new_file,(uint32_t)&retcode,0x0);

        if(retcode == 1){
                int8_t del_ret;
                syscall(DELETE,(uint32_t)&new_file,(uint32_t)&del_ret,0x0);
                if(del_ret == 0){
                        syscall(WRITE,(uint32_t)&new_file,(uint32_t)&retcode,0x0);
                }else{
                        puts("cat: failed to overwrite existing entry", BIOS_RED);
                        putchar('\n', BIOS_WHITE);
                        return;
                }
        }

        puts("cat: ", BIOS_YELLOW);
        puts(filename, BIOS_YELLOW);

        if(retcode == 0){
                puts(": written", BIOS_YELLOW);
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
}
