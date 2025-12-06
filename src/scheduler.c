#include "header/process/scheduler.h"
#include "header/cpu/portio.h"

static int sched_last_idx = -1;

void activate_timer_interrupt(void) {
        __asm__ volatile("cli");
        // Setup how often PIT fire
        uint32_t pit_timer_counter_to_fire = PIT_TIMER_COUNTER;
        out(PIT_COMMAND_REGISTER_PIO, PIT_COMMAND_VALUE);
        out(PIT_CHANNEL_0_DATA_PIO, (uint8_t) (pit_timer_counter_to_fire & 0xFF));
        out(PIT_CHANNEL_0_DATA_PIO, (uint8_t) ((pit_timer_counter_to_fire >> 8) & 0xFF));
    
        // Activate the interrupt
        out(PIC1_DATA, in(PIC1_DATA) & ~(1 << IRQ_TIMER));
}


void scheduler_init(){
        activate_timer_interrupt();

        int idx = 0;
        for(int i = 0; i < PROCESS_COUNT_MAX; i++){
                if(_process_list[i].metadata.state == WAITING) {
                idx = i;
                break;
                }
        } 

        if(idx == PROCESS_COUNT_MAX){
                return;
        }
        else{
                _process_list[idx].metadata.state = RUNNING;
        }
};

void scheduler_save_context_to_current_running_pcb(struct Context ctx){
        struct ProcessControlBlock* current_process = process_get_current_running_pcb_pointer();
        if (current_process != NULL) {
                current_process->context = ctx;
        }
}

void scheduler_switch_to_next_process(void){

        // Attempting to implement round robin
        // We don't need to handle how long a process gets, the PIT will send IRQ0 that triggers every 1000Hz
        // Iterate over _process_list and check which one is WAITING, so we always get the lowest idx first 

        // get current process 
        struct ProcessControlBlock* curr_pcb = process_get_current_running_pcb_pointer();
        int prev_running_idx = -1;

        // update state of process to be disabled
        if (curr_pcb != NULL) {
                // Find its index, compare its address
                for (int i = 0; i < PROCESS_COUNT_MAX; i++) {
                        if (&_process_list[i] == curr_pcb) {
                                prev_running_idx = i;
                                break;
                        }
                }
        
                if (curr_pcb->metadata.state == RUNNING) {
                        // set it to wait
                        curr_pcb->metadata.state = WAITING;
                }

                // set current running index to schedule last index
                if (prev_running_idx != -1) {
                    sched_last_idx = prev_running_idx;
                }
                
        }

        // find the next available process
        // Iterate through the process list circularly, starting from the one after sched_last_idx.
        struct ProcessControlBlock *next_pcb = NULL;
        int next_potential_idx = 0;
        
        for (int i = 0; i < PROCESS_COUNT_MAX; i++) {
                next_potential_idx = (sched_last_idx + 1 + i) % PROCESS_COUNT_MAX;

                if (_process_list[next_potential_idx].metadata.state == WAITING) {

                        next_pcb = &_process_list[next_potential_idx];

                        next_pcb->metadata.state = RUNNING;

                        break;
                }
        }

        if(next_pcb == NULL || next_potential_idx == sched_last_idx){
                paging_use_page_directory(curr_pcb->context.page_directory_virtual_addr);
                process_context_switch(curr_pcb->context);
        }
        else{
                paging_use_page_directory(next_pcb->context.page_directory_virtual_addr);
                process_context_switch(next_pcb->context);
        }

}
