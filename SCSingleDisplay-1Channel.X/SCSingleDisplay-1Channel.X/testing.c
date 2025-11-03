
#include "defines.h"
#include <avr/io.h>
#include "util/delay.h"
#include "testing.h"
#include "misc.h"
#include "seven_seg.h"
#include "uart.h"

void kbd_test(void){
    while(1){
        key_press = 0;
        while(key_press != 1);
        uart_send_char(key,UART_232A);
        if(key == ESC){
            break;
        }
    }
}
