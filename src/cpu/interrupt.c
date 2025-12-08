#include "header/cpu/interrupt.h"
#include "header/cpu/portio.h"
#include "header/driver/keyboard.h"
#include "header/cpu/gdt.h"
#include "header/filesystem/ext2.h"
#include "header/text/shelltext.h"
#include "header/text/welcome.h"
#include "header/process/scheduler.h"
#include "header/stdlib/string.h"

struct TSSEntry _interrupt_tss_entry = {
        .ss0  = GDT_KERNEL_DATA_SEGMENT_SELECTOR,
};


void io_wait(void)
{
        out(0x80, 0);
}

void pic_ack(uint8_t irq)
{
        if (irq >= 8)
                out(PIC2_COMMAND, PIC_ACK);
        out(PIC1_COMMAND, PIC_ACK);
}

void pic_remap(void)
{
        // Starts the initialization sequence in cascade mode
        out(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4);
        io_wait();
        out(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4);
        io_wait();
        out(PIC1_DATA, PIC1_OFFSET); // ICW2: Master PIC vector offset
        io_wait();
        out(PIC2_DATA, PIC2_OFFSET); // ICW2: Slave PIC vector offset
        io_wait();
        out(PIC1_DATA, 0b0100); // ICW3: tell Master PIC, slave PIC at IRQ2 (0000 0100)
        io_wait();
        out(PIC2_DATA, 0b0010); // ICW3: tell Slave PIC its cascade identity (0000 0010)
        io_wait();

        out(PIC1_DATA, ICW4_8086);
        io_wait();
        out(PIC2_DATA, ICW4_8086);
        io_wait();

        // Disable all interrupts
        out(PIC1_DATA, PIC_DISABLE_ALL_MASK);
        out(PIC2_DATA, PIC_DISABLE_ALL_MASK);
}

void set_tss_kernel_current_stack(void) {
        uint32_t stack_ptr;
        // Reading base stack frame instead esp
        __asm__ volatile ("mov %%ebp, %0": "=r"(stack_ptr) : /* <Empty> */);
        // Add 8 because 4 for ret address and other 4 is for stack_ptr variable
        _interrupt_tss_entry.esp0 = stack_ptr + 8; 
}
    

void activate_keyboard_interrupt(void)
{
        out(PIC1_DATA, in(PIC1_DATA) & ~(1 << IRQ_KEYBOARD));
}

void syscall(struct InterruptFrame frame) {
        switch (frame.cpu.general.eax) {
                case 0:
                        // read syscall
                        *((int8_t*) frame.cpu.general.ecx) = read((struct EXT2DriverRequest*) frame.cpu.general.ebx);
                        break;
                
                case 1:
                        // read_directory syscall
                        *((int8_t*) frame.cpu.general.ecx) = read_directory((struct EXT2DriverRequest*) frame.cpu.general.ebx);
                        break;
                
                case 2:
                        // write syscall
                        *((int8_t*) frame.cpu.general.ecx) = write((struct EXT2DriverRequest*) frame.cpu.general.ebx);
                        break;
                
                case 3:
                        // delete syscall
                        *((int8_t*) frame.cpu.general.ecx) = delete(*(struct EXT2DriverRequest*) frame.cpu.general.ebx);
                        break;
                
                case 4:
                        // get_keyboard_buffer syscall
                        get_keyboard_buffer((char*) frame.cpu.general.ebx);
                        break;

                case 5:
                        // putchar syscall
                        put_char((char)frame.cpu.general.ebx,(uint8_t)frame.cpu.general.ecx);
                        break;

                case 6:
                        // putchars syscall
                        puts_len(
                        (char*) frame.cpu.general.ebx, 
                        frame.cpu.general.ecx, 
                        frame.cpu.general.edx
                        );
                        break;
                case 7: 
                        // activaet_keyboard syscall
                        keyboard_state_activate();
                        break;
                case 8:
                        // deactivate_keyboard syscall
                        keyboard_state_deactivate();
                        break;
                case 9:
                        // get_prompt syscall
                        *((char*)frame.cpu.general.ebx) = get_end_of_buffer();
                        *((uint32_t*)frame.cpu.general.ecx) = (uint32_t)get_kb_buf_len();
                        char temp = get_end_of_buffer();
                        if(temp =='\n'){
                                get_keyboard_buffer((char*)frame.cpu.general.edx);
                                clear_keyboard_buffer();
                        }
                        break;
                
                case 10:
                        // clear framebuffer terminal
                        framebuffer_clear();
                        break;
                case 11:
                        // exit program
                        // wtf so we load all of the context from the interrupt frame just to set the state inactive
                        struct Context c;
                        c.cpu = frame.cpu;
                        c.eflags = frame.int_stack.eflags;
                        c.eip = frame.int_stack.eip;
                        c.page_directory_virtual_addr = process_get_current_running_pcb_pointer()->context.page_directory_virtual_addr;
                        process_get_current_running_pcb_pointer()->metadata.state = INACTIVE;
                        scheduler_save_context_to_current_running_pcb(c);
                        break;
                
                case 12:
                        // exec syscall
                        // creates new process
                        struct EXT2DriverRequest req;
                        memcpy(&req,(struct EXT2DriverRequest*)frame.cpu.general.ebx,sizeof(struct EXT2DriverRequest));
                        char name[255];
                        memset(name,0x0,sizeof(name));
                        memcpy(name,req.name,strlen(req.name));
                        req.name = name;
                        *((int8_t *)frame.cpu.general.ecx) =  process_create_user_process(req);
                        break;
                
                case 13:
                        // kill syscall
                        // terminates process based off the PID
                        uint32_t pid = *(uint32_t*)frame.cpu.general.ebx;

                        // let's keep the convention of 0 being success, and -1 unknown
                        if(process_destroy(pid)){
                                *((int8_t *)frame.cpu.general.ecx) = 0;
                        }
                        else{
                                *((int8_t *)frame.cpu.general.ecx) = -1;
                        }
                        break;
                
                case 14:
                        
                        // ps syscall
                        // lists all of the RUNNING process
                        struct ProcessMetadata *prog_list = (struct ProcessMetadata *) frame.cpu.general.ebx;
                        int count = 0;
                        
                        for(int i = 0; i < PROCESS_COUNT_MAX; i++){
                                if(_process_list[i].metadata.state != INACTIVE){
                                        prog_list[count].pid = _process_list[i].metadata.pid;
                                        memcpy(prog_list[count].name, _process_list[i].metadata.name, 8);
                                        prog_list[count].state = _process_list[i].metadata.state;
                                        count++;
                                }
                        }

                        *((int8_t *)frame.cpu.general.ecx) = count;
                        break;
                
                case 15:
                        
                        // print time string syscall
                        framebuffer_write_string(23,60,(char*)frame.cpu.general.ebx,0xf,0x9);
                        break;
                
                case 16:
                        
                        // check running process syscall
                        *((int8_t *)frame.cpu.general.ecx) = 0;

                        for(int i = 0; i < PROCESS_COUNT_MAX; i++){
                                if(_process_list[i].metadata.state != INACTIVE){
                                        int32_t size = strlen(_process_list->metadata.name);
                                        int comp = memcmp(_process_list[i].metadata.name,(char*)frame.cpu.general.ebx,size);
                                        if(comp == 0){
                                                *((int8_t *)frame.cpu.general.ecx) = 1;
                                                break;
                                        }
                                }
                        }
                        break;
                
                case 19:
                        // shutdown syscall: show goodbye then halt
                        show_goodbye();
                        break;
                
                case 17:
                        
                        // delete dir entry
                        uint32_t parent_inode = ((uint32_t)frame.cpu.general.ebx);
                        uint32_t current_inode = ((uint32_t)frame.cpu.general.ecx);
                        *((uint8_t*) frame.cpu.general.edx) = delete_dir_entry(parent_inode,current_inode);
                        break;
                
                case 18:

                        // write dir entry
                        uint32_t p_inode = (uint32_t)frame.cpu.general.ebx;
                        struct EXT2DirectoryEntry* fileEntry = (struct EXT2DirectoryEntry*)frame.cpu.general.ecx;
                        *((uint8_t*) frame.cpu.general.edx) = write_to_dir_table(p_inode,fileEntry);
                        if (*((uint8_t*) frame.cpu.general.edx) == 0){
                                struct EXT2Inode inode = get_inode(fileEntry->inode);
                                struct BlockBuffer first;
                                memset(&first,0x0,sizeof(struct BlockBuffer));
                                read_blocks(&first,inode.i_block[0],1);
                                uint8_t* jump_ptr = (uint8_t*)&first;
                                jump_ptr+=12; // skip to dotdot entry
                                struct EXT2DirectoryEntry* secondEntry  = (struct EXT2DirectoryEntry*)jump_ptr;
                                secondEntry->inode = p_inode;
                                write_blocks(&first,inode.i_block[0],1); 
                        }
                        break;

        }
}

void main_interrupt_handler(struct InterruptFrame frame)
{
        switch (frame.int_number)
        {       
                case STACK_SEGMENT_FAULT:
                        // Handle stack segment fault
                        __asm__("hlt");
                        break;

                case PAGE_FAULT:
                        uint32_t current_process = process_get_current_running_pcb_pointer()->metadata.pid;
                        pic_ack(IRQ_TIMER); 
                        scheduler_switch_to_next_process();
                        process_destroy(current_process);
                        // __asm__("hlt");
                        break;

                // Keyboard ISR Interrupt Vector, chip reserves up to 0x20 for process exception
                case PIC1_OFFSET + IRQ_KEYBOARD:
                        keyboard_isr();
                        break;
                
                case PIC1_OFFSET + IRQ_TIMER:
                        struct Context c;
                        c.cpu = frame.cpu;
                        c.eflags = frame.int_stack.eflags;
                        c.eip = frame.int_stack.eip;
                        c.page_directory_virtual_addr = process_get_current_running_pcb_pointer()->context.page_directory_virtual_addr;
                        scheduler_save_context_to_current_running_pcb(c);
                        pic_ack(IRQ_TIMER);
                        scheduler_switch_to_next_process();
                        break;
                
                case GENERAL_PROTECTION_FAULT:
                        uint32_t current_process_to_kill = process_get_current_running_pcb_pointer()->metadata.pid;
                        pic_ack(IRQ_TIMER); 
                        scheduler_switch_to_next_process();
                        process_destroy(current_process_to_kill);
                        __asm__("hlt");
                        break;
                
                case SYSCALL_CALL:
                        // Handle syscall
                        syscall(frame);
                        break;
                
                default:
                        // Handle other interrupts
                        __asm__("hlt");
                        break;
        }
}
    
