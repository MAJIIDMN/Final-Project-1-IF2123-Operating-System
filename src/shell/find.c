#include "../header/shell/find.h"

void initQueue(struct InodeQueue* iq){
        memset(iq, 0x0, sizeof(*iq));
        iq->head = 0;
        iq->tail = 0;
        iq->Neff = 0;
        iq->Neff_inodes = 0;
}

bool isInodeChecked(struct InodeQueue* iq, uint32_t check_inode){

        for(int i = 0; i < iq->Neff_inodes; i++){
                if(iq->found_inodes[i] == check_inode){
                        return true;
                }
        }

        return false;
}

void enqueue(struct InodeQueue* iq, uint32_t inode){
        
        if(((iq->tail != iq->head) || (iq->Neff == 0)) && !isInodeChecked(iq,inode)){
                iq->list[iq->tail] = inode;
                iq->tail++;
                if(iq->tail == MAX_QUEUE){
                        iq->tail = 0;
                }
                iq->Neff++;
                iq->found_inodes[iq->Neff_inodes] = inode;
                iq->Neff_inodes++;
        }
}

uint32_t dequeue(struct InodeQueue* iq){
        
        if(iq->Neff>0){
                uint32_t ret_val = iq->list[iq->head];
                iq->head++;
                if(iq->head < 0){
                        iq->head = MAX_QUEUE-1;
                }
                iq->Neff--;
                return ret_val;
        }
        else{
                return 0;
        }
}

void print_path(uint32_t found_inode, uint32_t p_inode)
{
        struct BlockBuffer dir_table[MAX_BB_SIZE];
        struct EXT2DriverRequest request;
        int8_t retcode;
        uint32_t parent_inode = p_inode;
        uint32_t curr_inode = found_inode;
        char path_to_curr_dir[MAX_DIR_NAME*4];
        memset(path_to_curr_dir,0x0,sizeof(path_to_curr_dir));

        path_to_curr_dir[0] = '/';

        memset(dir_table,0x0,BLOCK_SIZE*MAX_BB_SIZE);

        request.buf = dir_table;
        request.buffer_size = sizeof(dir_table);
        request.name = ".\0";
        request.name_len = 1;
        request.parent_inode = parent_inode;
        request.is_directory = true;

        while(curr_inode != 2)
        {       
                // debugging puts, leaving it here for now
                // puts(shell_state.path_to_curr_dir,BIOS_YELLOW);

                syscall(READ_DIRECTORY, (uint32_t)&request, (uint32_t)&retcode, 0);

                uint32_t entry_byte = 0;

                uint8_t* walker_ptr = (uint8_t*)dir_table;
                struct EXT2DirectoryEntry* entry_ptr = (struct EXT2DirectoryEntry*)dir_table;

                uint32_t temp_inode = 0;

                while(entry_byte < BLOCK_SIZE*MAX_BB_SIZE){

                        entry_ptr = (struct EXT2DirectoryEntry*)walker_ptr;

                        if(!memcmp(entry_ptr->name, "..",2)){
                                temp_inode = parent_inode;
                                parent_inode = entry_ptr->inode;
                        }
                        else if(entry_ptr->inode == curr_inode){
                                uint32_t end = strlen(path_to_curr_dir) + entry_ptr->name_len;
                                memmove(&path_to_curr_dir[entry_ptr->name_len+1],path_to_curr_dir,strlen(path_to_curr_dir));
                                memcpy(&path_to_curr_dir[1],entry_ptr->name,entry_ptr->name_len);
                                path_to_curr_dir[0] = '/';
                                curr_inode = temp_inode;
                                if(entry_ptr->file_type != EXT2_FT_DIR){
                                        path_to_curr_dir[end] = ' ';
                                }
                                break;
                        }
                        entry_byte+=entry_ptr->rec_len;
                        walker_ptr+=entry_ptr->rec_len;
                }

                request.parent_inode = parent_inode;
        }

        puts(path_to_curr_dir,BIOS_YELLOW);
        putchar('\n',BIOS_WHITE);
}

void find(char* arg){
        
        bool found = false;
        uint32_t inode_found = 0;
        uint32_t parent_inode = 0;

        struct InodeQueue iq;
        initQueue(&iq);
        enqueue(&iq,ROOT_INODE);

        struct BlockBuffer dir_table[MAX_BB_SIZE];
        memset(&dir_table,0x0,sizeof(dir_table));

        while(iq.Neff!=0){

                parent_inode = dequeue(&iq);

                struct EXT2DriverRequest req = {
                        .buf = dir_table,
                        .buffer_size = BLOCK_SIZE * MAX_BB_SIZE,
                        .name = ".",
                        .name_len = 1,
                        .parent_inode = parent_inode,
                        .is_directory = true
                };

                int8_t retcode;

                syscall(READ_DIRECTORY,(uint32_t)&req,(uint32_t)&retcode,0x0);

                if(retcode == 0){

                        uint8_t* walker_ptr = (uint8_t*)&dir_table;
                        struct EXT2DirectoryEntry* dir_entry = (struct EXT2DirectoryEntry*) &dir_table;

                        while(dir_entry->inode!=0){
                                
                                dir_entry = (struct EXT2DirectoryEntry*) walker_ptr;
                                
                                bool is_dot   = (dir_entry->name_len == 1 && memcmp(dir_entry->name, ".", 1) == 0);
                                bool is_dotdot = (dir_entry->name_len == 2 && memcmp(dir_entry->name, "..", 2) == 0);

                                if(!is_dot && !is_dotdot){
                                        if(dir_entry->file_type == EXT2_FT_DIR){
                                                enqueue(&iq,dir_entry->inode);
                                        }
                                        if(memcmp(arg,dir_entry->name,strlen(arg)) == 0 && dir_entry->name_len!=0 &&dir_entry->name_len == strlen(arg)){
                                                found = true;
                                                inode_found = dir_entry->inode;
                                                print_path(inode_found,parent_inode);
                                        }
                                }

                                walker_ptr+=dir_entry->rec_len;
                        }

                }

        }

        if(!found){
                puts("find: file not found in the filesystem\n",BIOS_RED);
        }



}