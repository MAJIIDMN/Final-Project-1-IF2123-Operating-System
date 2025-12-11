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

        char badapple_frame[FRAME_SIZE+13]; // 12*41 + 12 newlines + null
        memset(badapple_frame,0x0,sizeof(badapple_frame));

        while(badapple_data[data_idx]!=0x0){
                // Skip "Frame: N\n" header line
                while(badapple_data[data_idx]!='\n' && badapple_data[data_idx]!=0x0){
                        data_idx++;
                }
                if(badapple_data[data_idx]=='\n') data_idx++; // skip newline after header

                // Read 12 lines of 41 chars each (with newlines)
                memset(badapple_frame, 0x0, sizeof(badapple_frame));
                uint32_t frame_idx = 0;
                for(int row = 0; row < 12; row++){
                        // Read 41 chars for this row
                        for(int col = 0; col < 41 && badapple_data[data_idx]!='\n' && badapple_data[data_idx]!=0x0; col++){
                                badapple_frame[frame_idx++] = badapple_data[data_idx++];
                        }
                        // Skip newline at end of row
                        if(badapple_data[data_idx]=='\n') data_idx++;
                        // Add newline to frame buffer for display
                        badapple_frame[frame_idx++] = '\n';
                }

                // Display frame
                syscall(CLEAR_FRAMEBUFFER,0x0,0x0,0x0);
                puts(badapple_frame,BIOS_WHITE);
                delay(3200);

                // Skip blank line separator
                while(badapple_data[data_idx]=='\n' && badapple_data[data_idx]!=0x0){
                        data_idx++;
                }
        }

        puts("the end of the frame... \n",BIOS_YELLOW);

};

