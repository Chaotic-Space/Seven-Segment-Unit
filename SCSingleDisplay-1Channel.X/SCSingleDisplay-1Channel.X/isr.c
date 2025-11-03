#include <avr/interrupt.h>
#include <avr/io.h>
#include "isr.h"
#include "defines.h"
//#include "vars.h"


ISR(ADC0_RESRDY_vect){
    static unsigned char chan = 0;
//    static unsigned char acc_count = 0;
    unsigned int result;

    result = ADC0.RES;
    if(chan & 0x01){
        channel1 = (result >> 4);
        chan++;
        ADC0.MUXPOS = 21;
    }
    else{
        channel2 = (result >> 4);
        chan++;
        ADC0.MUXPOS = 20;
        data_acquired = 1;
    }
//    ADC0.INTFLAGS = ADC_RESRDY_bm;      //Reset interrupt flag
}
//------------------------------------------------------------------------------------
/*
 * Interrupt every 2mSec. Run keyboard state machine. Use this ISR to generate
 * non-blocking or blocking delays as and when needed.
 */
ISR(TCA0_OVF_vect){
    static volatile unsigned char col,row,temprow,tempcol;

    TCA0.SINGLE.INTFLAGS |= TCA_SINGLE_OVF_bm;  //Clear interrupt flag
    PORTD.OUTTGL = 0x02;   //Toggle PortD1. For debugging
    switch (kbd_state){
        case WAITING_FOR_PRESS:
            set_row_scan_config();
            read_row_col(&row,&col);
            if(row != ROW_MASK){
                set_col_scan_config();
                read_row_col(&temprow,&col);
                kbd_state = PRESS_DEBOUNCE;
                debounce = KBD_DEBOUNCE;
               // key_press = 1;
            }
            break;

        case PRESS_DEBOUNCE:
            if(debounce != 0){
                debounce--;
                if(debounce == 0){
                    //key_press = 1;
                    set_row_scan_config();
                    read_row_col(&temprow,&tempcol);
                    if(temprow != row){  //Reset state machine. False key press
                        //key_press = 1;
                        kbd_state = WAITING_FOR_PRESS;
                        key_press = 0;
                        key_release = 0;
                        debounce = 0;
                        set_row_scan_config();
                    }
                    else{   //Key press is valid. Get row,col (Row is already read in)
                        set_col_scan_config();
                        read_row_col(&temprow,&tempcol);
                        if(tempcol != col){ //Wrong column. False keypress
                            kbd_state = WAITING_FOR_PRESS;
                            key_press = 0;
                            key_release = 0;
                            debounce = 0;
                            set_row_scan_config();
                        }
                        else{       //Really valid key press
                            key = ((row & ROW_MASK)>>2);
                            key |= ((col & COL_MASK) >> 2);
                            key_press = 1;
                            kbd_state = WAITING_FOR_RELEASE;
                            key_press_time = 0;
                        }
                    }
                }
            }
            break;

        case WAITING_FOR_RELEASE:
            key_press_time++;
            set_col_scan_config();
            read_row_col(&temprow,&tempcol);
            if(tempcol == COL_MASK){        //Key is released
//                key_release = 1;
                kbd_state = RELEASE_DEBOUNCE;
                debounce = KBD_DEBOUNCE;
            }
            break;

        case RELEASE_DEBOUNCE:
            key_press_time++;
            if(debounce != 0){
                debounce--;
                if(debounce == 0){
                    read_row_col(&temprow,&tempcol);
                    if(tempcol != COL_MASK){
                        kbd_state = WAITING_FOR_RELEASE;
                    }
                    else {
                        key_release = 1;
                        key_press = 0;
                        set_row_scan_config();
                        row = 0x00;
                        col = 0x00;
                        kbd_state = WAITING_FOR_PRESS;
//                        reset_kbd_state_machine();
                    }
                }
            }
            break;

        default:
            key_release = 0;
            key_press = 0;
            key_press_time = 0;
            debounce = 0;
            kbd_state = WAITING_FOR_PRESS;
            break;

    }

    if(timeout != 0){
        timeout--;
        if(timeout == 0){
            timeout_over = 1;
//            data_acquired = 1;      //For debugging only
        }
    }
    if(acquire_data != 0){
        acquire_data--;
        if(acquire_data == 0){
//            ADC0.COMMAND = ADC_STCONV_bm;
            acquire_data = 50;
            data_acquired = 1;
        }
    }
    if(enter_timeout != 0){
        enter_timeout--;
        if(enter_timeout == 0){
            enter_time_over = 1;
            enter_state = NO_LOCK;
        }
    }

}

//static void reset_kbd_state_machine(void){
//    kbd_state = WAITING_FOR_PRESS;
//    key_release = 0;
////    key = 0x0;      //Invalid, unless all 8 keys are pressed by someone at the same time
//    debounce = 0;
// //   set_row_scan_config();
//}

static void read_row_col(volatile unsigned char *row, volatile unsigned char *col){
    *row = PORTE.IN;
    *row &= ROW_MASK;
    *col = PORTE.IN;
    *col &= COL_MASK;
}

/*
 * Rows in input mode with pullups enabled.
 * Columns in output mode and low
 */
static void set_row_scan_config(void){
    PORTE.DIR &= ~ROW_MASK;
    PORTE.DIR |= COL_MASK;
    PORTE.OUT &= ~COL_MASK;
    PORTE.PIN7CTRL = PORT_PULLUPEN_bm;  //Enable pullup on row pins
    PORTE.PIN6CTRL = PORT_PULLUPEN_bm;
    PORTE.PIN5CTRL = PORT_PULLUPEN_bm;
    PORTE.PIN4CTRL = PORT_PULLUPEN_bm;
}

/*
 * Columns in input mode with pullups enabled
 * Rows in output mode and low
 */
static void set_col_scan_config(void){
    PORTE.DIR &= ~COL_MASK;
    PORTE.DIR |= ROW_MASK;
    PORTE.OUT &= ~COL_MASK;
    PORTE.PIN3CTRL = PORT_PULLUPEN_bm;
    PORTE.PIN2CTRL = PORT_PULLUPEN_bm;
}