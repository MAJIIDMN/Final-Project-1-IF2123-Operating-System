#include "../header/shell/badapple.h"

void delay(volatile unsigned int milliseconds) {
    
        for (volatile unsigned int i = 0; i < milliseconds; ++i) {
                for (volatile unsigned int j = 0; j < CYCLES_PER_MS; ++j) {
                        // do nothing
                }
        }
}

void badapple(){

        syscall(CLEAR_FRAMEBUFFER,0x0,0x0,0x0);
        
        char badapple_data[FILE_SIZE];
        memset(badapple_data,0x0,FILE_SIZE);

        struct EXT2DriverRequest badapple_req = {
                .buf = badapple_data,
                .buffer_size = FILE_SIZE,
                .is_directory = false,
                .name = "badapple",
                .name_len = 8,
                .parent_inode = 2
        };

        int retcode;

        syscall(READ,(uint32_t)&badapple_req,(uint32_t)&retcode,0x0);

        if(retcode == 1 || retcode == 3){
                puts("badapple: file not found or not a file \n",BIOS_RED);
                return;
        }
        else if(retcode == 2){
                puts("badapple: file size too big \n",BIOS_RED);
                return;
        }
        else if(retcode == 4){
                puts("badapple: parent inode invalid\n",BIOS_RED);
                return;
        }
        else{
                puts("badapple: unknown error\n",BIOS_RED);
        }

        uint32_t data_idx = 0;

        bool is_frame_num = true;
        bool is_double_nl = false;

        char badapple_frame[FRAME_SIZE+1];
        memset(badapple_frame,0x0,sizeof(badapple_frame));
        uint32_t frame_idx = 0;

        while(badapple_data[data_idx]!=0x0){
                if(is_frame_num){
                        while(badapple_data[data_idx]!='\n'){
                                data_idx++;
                        }
                        is_frame_num = false;
                }
                else if(!is_frame_num && !is_double_nl){
                        int count = 0;
                        while (count < FRAME_SIZE)
                        {
                                badapple_frame[frame_idx] = badapple_data[data_idx];
                                data_idx++;
                                frame_idx++;
                                count++;
                        }
                        syscall(CLEAR_FRAMEBUFFER,0x0,0x0,0x0);
                        puts(badapple_frame,BIOS_WHITE);
                        delay(3200);
                        memset(badapple_frame,0x0,FRAME_SIZE);
                        frame_idx = 0;
                        is_double_nl = true;
                }
                else if(is_double_nl){
                        data_idx++;
                        is_frame_num = true;
                        is_double_nl = false;
                }

                data_idx++;
        }

        puts("the end of the frame... \n",BIOS_YELLOW);

};

