#include "../header/shell/mv.h"


void mv(char* arg1, char* arg2, uint32_t curr_dir_inode){

        // to whoever is reading this code i'm very sorry in advance
        // the initial approach of moving a file was to copy and delete the old one
        // unfortunately that way f*cking sucks because you can't move directories
        // the correct way is to just update the entry in the directory table
        // but since i've written the initial approach, i'm not taking any chances
        // so there's literally two different methods for moving a file and a directory

        bool is_dir = false;
        
        struct BlockBuffer data[MAX_BB_SIZE];
        memset(&data,0x0,sizeof(data));

        struct EXT2DriverRequest data_req = {
                .buf = &data,
                .buffer_size = sizeof(data),
                .is_directory = is_dir,
                .name = arg1,
                .name_len = strlen(arg1),
                .parent_inode = curr_dir_inode
        };

        int8_t retcode1;

        syscall(READ,(uint32_t)&data_req,(uint32_t)&retcode1,0x0);

        if(retcode1 == 1){
                puts("mv: arg1 is not a file.. may be a directory\n", BIOS_RED);
                is_dir = true;
        }
        else if(retcode1 == 2){
                puts("mv: arg1 is too large to be copied \n", BIOS_RED);
                return;
        }
        else if(retcode1 == 3){
                puts("mv: arg1 is not found as a file.. may be a directory\n", BIOS_RED);
                is_dir = true;
        }
        else if(retcode1 == 4){
                puts("mv: are you even in a parent folder\n", BIOS_RED);
                return;
        }

        // this marks the seperation method for moving a file and a directory
        // ts so ahh cro ):
        if(is_dir){
                
                char* dot = ".";
                data_req.is_directory = true;
                data_req.name = dot;
                data_req.name_len = 1;

                int8_t retcode_dir;

                syscall(READ_DIRECTORY,(uint32_t)&data_req,(uint32_t)&retcode_dir,0x0);

                if(retcode_dir == 1){
                        puts("mv: arg1 is not a folder \n", BIOS_RED);
                        return;
                }
                else if(retcode_dir == 2){
                        puts("mv: arg1 is not found \n", BIOS_RED);
                        return;
                }
                else if(retcode_dir == 3){
                        puts("mv: arg1 has invalid parent folder\n", BIOS_RED);
                        return;
                }

                uint8_t* data_walker = (uint8_t*)&data;
                struct EXT2DirectoryEntry* data_entry = (struct EXT2DirectoryEntry*) data_walker;

                // get the EXT2DirEntry arg1
                struct EXT2DirectoryEntry entry;
                memset(&entry,0x0,sizeof(struct EXT2DirectoryEntry));

                // find inode of arg2
                uint32_t inode2 = 0;

                bool found1 = false;
                bool found2 = false;

                while(data_entry->inode!=0 && (!found1 || !found2)){

                        data_entry = (struct EXT2DirectoryEntry*) data_walker;
                        
                        int comp1 = memcmp(data_entry->name,arg1,data_entry->name_len);
                        int comp2 = memcmp(data_entry->name,arg2,data_entry->name_len);
                        if((comp1 == 0) && data_entry->name_len == strlen(arg1)){
                                memcpy(&entry,data_entry,sizeof(struct EXT2DirectoryEntry));
                                entry.rec_len = ((8 + entry.name_len + 3) / 4) * 4;
                                found1 = true;
                        }
                        if((comp2 == 0) && data_entry->name_len == strlen(arg2)){
                                inode2 = data_entry->inode;
                                found2 = true;
                        }

                        data_walker+=data_entry->rec_len;

                }
                
                uint8_t retcode = 0;

                if(inode2 != 0){
                        syscall(DELETE_DIR_ENTRY,curr_dir_inode,entry.inode,(uint32_t)&retcode);
                        syscall(WRITE_DIR_ENTRY,(uint32_t)inode2,(uint32_t)&entry,(uint32_t)&retcode);
                }
                else{
                        memset(entry.name,0x0,strlen(entry.name));
                        memcpy(entry.name,arg2,strlen(arg2));
                        entry.name_len = strlen(arg2);
                        entry.rec_len = ((8 + entry.name_len + 3) / 4) * 4;
                        syscall(DELETE_DIR_ENTRY,curr_dir_inode,entry.inode,(uint32_t)&retcode);
                        syscall(WRITE_DIR_ENTRY,(uint32_t)curr_dir_inode,(uint32_t)&entry,(uint32_t)&retcode);
                }

                if(retcode == 0){
                        puts("mv: directory moved succesfully\n",BIOS_YELLOW);
                }
                else{
                        puts("mv: directory failed to move\n",BIOS_RED);
                }
                
        }
        
        else{
                struct BlockBuffer dir_entries[MAX_BB_SIZE];
                memset(&dir_entries,0x0,sizeof(dir_entries));

                struct EXT2DriverRequest dir_req = {
                        .buf = &dir_entries,
                        .buffer_size = sizeof(dir_entries),
                        .is_directory = true,
                        .name = arg2,
                        .name_len = strlen(arg2),
                        .parent_inode = curr_dir_inode
                };

                int8_t retcode2;

                syscall(READ_DIRECTORY,(uint32_t)&dir_req,(uint32_t)&retcode2,0x0);

                if(retcode2 == 1 || retcode2 == 2){
                        puts("mv: arg2 is not a directory... renaming file to arg2\n", BIOS_YELLOW);
                        data_req.name = arg2;
                        data_req.name_len = strlen(arg2);
                }
                else if(retcode2 == 3 || retcode2 == 4){
                        puts("mv: arg2 parent folder invalid \n", BIOS_RED);
                        return;
                }
                else if(retcode2 == -1){
                        puts("mv: arg2 directory table may be too large, use <insert alternative> instead\n", BIOS_RED);
                        return;
                }

                uint8_t* dir_req_walker = (uint8_t*)&dir_entries;
                struct EXT2DirectoryEntry* entry = (struct EXT2DirectoryEntry*) dir_req_walker;

                uint8_t to_find = '.';

                if(retcode2 == 1 || retcode2 == 2){
                        data_req.parent_inode = curr_dir_inode;
                }

                else if(retcode2 == 0){
                        uint32_t temp_inode = 0;

                        while (entry->inode != 0)
                        {       
                                entry = (struct EXT2DirectoryEntry*) dir_req_walker;

                                if(memcmp(entry->name, &to_find,1) == 0){
                                        temp_inode = entry->inode; 
                                        break;
                                }

                                dir_req_walker+=entry->rec_len;

                        }

                        data_req.parent_inode = temp_inode;
                }

                int8_t retcode3;

                syscall(WRITE,(uint32_t)&data_req,(uint32_t)&retcode3,0x0);

                if(retcode3 == 1){
                        puts("mv: file already exists \n", BIOS_RED);
                        return;
                }
                else if(retcode3 == 2){
                        puts("mv: invalid parent directory (?) \n", BIOS_RED);
                        return;
                }
                else if(retcode2 == -1){
                        puts("mv: invalid write (?)\n", BIOS_RED);
                        return;
                }
                else if(retcode3 == 0){
                        puts("mv: success\n", BIOS_LIGHT_MAGENTA);
                }

                data_req.buf = &data;
                data_req.buffer_size = sizeof(data);
                data_req.is_directory = false;
                data_req.name = arg1;
                data_req.name_len = strlen(arg1);
                data_req.parent_inode = curr_dir_inode;

                int8_t retcode_del;

                syscall(DELETE,(uint32_t)&data_req,(uint32_t)&retcode_del,0x0);

                if(retcode_del == 1){
                        puts("mv: arg1 is not found... somehow... \n", BIOS_RED);
                        return;
                }
                else if(retcode_del == 2){
                        puts("mv: arg1 is not empty\n", BIOS_RED);
                        return;
                }
                else if(retcode_del == 3){
                        puts("mv: arg1 parent folder invalid \n", BIOS_RED);
                        return;
                }
                else if(retcode_del == -1){
                        puts("mv: what's happening here... ?\n", BIOS_RED);
                        return;
                }
        }
};