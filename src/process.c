#include "header/process/process.h"
#include "header/memory/paging.h"
#include "header/stdlib/string.h"
#include "header/cpu/gdt.h"

struct process_state process_manager_state = {
        .active_process_count = 0,
        .last_pid = 0,
};

struct ProcessControlBlock _process_list[PROCESS_COUNT_MAX];

uint32_t process_generate_new_pid(void)
{       
        // look man im just going to assume it's always incremental
        return process_manager_state.last_pid++;
}


int32_t process_list_get_inactive_index(){
        
        for (int i = 0; i < PROCESS_COUNT_MAX; i++)
        {
                if (_process_list[i].metadata.state == INACTIVE)
                {
                        return i;
                }
        }
        return -1;
};

int32_t process_create_user_process(struct EXT2DriverRequest request)
{

        /*------------- START: Fail Condition Checks -------------*/

        int32_t retcode = PROCESS_CREATE_SUCCESS;
        if (process_manager_state.active_process_count >= PROCESS_COUNT_MAX)
        {
                retcode = PROCESS_CREATE_FAIL_MAX_PROCESS_EXCEEDED;
                goto exit_cleanup;
        }

        // Ensure entrypoint is not located at kernel's section at higher half
        if ((uint32_t)request.buf >= KERNEL_VIRTUAL_ADDRESS_BASE)
        {
                retcode = PROCESS_CREATE_FAIL_INVALID_ENTRYPOINT;
                goto exit_cleanup;
        }

        // Check whether memory is enough for the executable and additional frame for user stack
        uint32_t page_frame_count_needed = (request.buffer_size + PAGE_FRAME_SIZE +  PAGE_FRAME_SIZE)/PAGE_FRAME_SIZE;
        if (!paging_allocate_check(page_frame_count_needed) || page_frame_count_needed > PROCESS_PAGE_FRAME_COUNT_MAX)
        {
                retcode = PROCESS_CREATE_FAIL_NOT_ENOUGH_MEMORY;
                goto exit_cleanup;
        }
        
        /*-------------END: Fail Condition Checks -------------*/     

        
        // Process PCB
        int32_t p_index = process_list_get_inactive_index();

        if(p_index == -1){
                retcode = PROCESS_CREATE_FAIL_NOT_ENOUGH_MEMORY;
                goto exit_cleanup;
        }

        struct ProcessControlBlock *new_pcb = &(_process_list[p_index]);
        new_pcb->metadata.pid = process_generate_new_pid();
        new_pcb->metadata.state = WAITING;
        memcpy(new_pcb->metadata.name,request.name,strlen(request.name) < PROCESS_NAME_LENGTH_MAX ? strlen(request.name) : PROCESS_NAME_LENGTH_MAX);

        // No idea about this one
        // "Pembuatan virtual address space baru dengan page directory"

        /*------------- START: Allocate Virtual Address Space -------------*/

        // I assume we create a new page directory
        struct PageDirectory *new_pagedir = paging_create_new_page_directory();

        if(new_pagedir == NULL){
                retcode = PROCESS_CREATE_FAIL_NOT_ENOUGH_MEMORY;
                goto exit_cleanup;
        }

        // allocate virtual memory of created page directory to PCB
        new_pcb->context.page_directory_virtual_addr = new_pagedir;

        /*------------- END: Allocate Virtual Address Space -------------*/

        // what's loading an executable even about dawg
        // "Membaca dan melakukan load executable dari file system ke memory baru"

        /*------------- START: Loading Executable -------------*/

        // store the current page directory
        struct PageDirectory *current_page = paging_get_current_page_directory_addr();

        // allocates a page frame... for reading i guess... what...?
        void *program_base_addr = request.buf;
        if(!paging_allocate_user_page_frame(new_pagedir,program_base_addr)){
                retcode = PROCESS_CREATE_FAIL_NOT_ENOUGH_MEMORY;
                goto exit_cleanup;
        }

        // change page directory to a new virtual address space, new_pagedir?
        paging_use_page_directory(new_pagedir);

        int8_t read_status = read(&request);
        if(read_status!=0){
                memset(new_pcb,0x0,sizeof(struct ProcessControlBlock));
                paging_use_page_directory(current_page);
                retcode = PROCESS_CREATE_FAIL_FS_READ_FAILURE;
                goto exit_cleanup;
        }

        paging_use_page_directory(current_page);

        // update the pcb
        new_pcb->memory.virtual_addr_used[0] = program_base_addr;
        new_pcb->memory.page_frame_used_count++;

        /*------------- END: Loading Executable -------------*/

        // put the fries in the bag go get a j*b cro
        // "Menyiapkan state & context awal untuk program"

        /*------------- START: Context Init -------------*/
        
        // context initial state setup

        // index register
        new_pcb->context.cpu.index.esi = 0;
        new_pcb->context.cpu.index.edi = 0;
        
        // stack register
        new_pcb->context.cpu.stack.ebp = 0;
        new_pcb->context.cpu.stack.esp = 0x400000-4; // I mean surely this is correct... right?

        // general register
        new_pcb->context.cpu.general.eax = 0;
        new_pcb->context.cpu.general.ebx = 0;
        new_pcb->context.cpu.general.ecx = 0;
        new_pcb->context.cpu.general.edx = 0;

        // segment register
        uint32_t segment_val = GDT_USER_DATA_SEGMENT_SELECTOR | 0x3; // what in the...
        new_pcb->context.cpu.segment.gs = segment_val;
        new_pcb->context.cpu.segment.fs = segment_val;
        new_pcb->context.cpu.segment.es = segment_val; 
        new_pcb->context.cpu.segment.ds = segment_val;
        
        // eflags
        new_pcb->context.eflags |= CPU_EFLAGS_BASE_FLAG | CPU_EFLAGS_FLAG_INTERRUPT_ENABLE;

        // eip
        new_pcb->context.eip = 0;

        process_manager_state.active_process_count++;

        /*------------- END: Context Init -------------*/

exit_cleanup:
        return retcode;
}

bool process_destroy (uint32_t pid){
        for(int i = 0; i < PROCESS_COUNT_MAX; i++){
                if(_process_list[i].metadata.pid == pid){

                        // I'm just going to set the PCB to 0 lol
                        memset(&_process_list[i],0x0,sizeof(struct ProcessControlBlock));
                        _process_list[i].metadata.state = INACTIVE;
                        process_manager_state.active_process_count--;
                        return true;

                }
        }
        return false;
}

struct ProcessControlBlock* process_get_current_running_pcb_pointer(){
        
        for(int i = 0; i < PROCESS_COUNT_MAX; i++){
                if(_process_list[i].metadata.state == RUNNING){
                        return &_process_list[i];
                }
        }
            
        return NULL;
}