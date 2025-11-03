/*
 * File:   main.c
 * Author: archis
 *
 * Created on 19 May, 2022, 9:43 PM
 */


//#include <xc.h>
#include <avr/io.h>
#include "init.h"
#include "load_data.h"
#include "uart.h"
#include "defines.h"
#include "seven_seg.h"
#include "user_input.h"
#include "calibrate.h"
#include "misc.h"
#include "vars.h"

#include <stdio.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <avr/lock.h>


FUSES = {
	.WDTCFG = 0x00, // WDTCFG {PERIOD=OFF, WINDOW=OFF}
	.BODCFG = 0x45, // BODCFG {SLEEP=ENABLE, ACTIVE=ENABLE, SAMPFREQ=128Hz, LVL=BODLEVEL2}
	.OSCCFG = 0xF8, // OSCCFG {CLKSEL=OSCHF}
	.SYSCFG0 = 0xD2, // SYSCFG0 {EESAVE=CLEAR, RSTPINCFG=GPIO, CRCSEL=CRC16, CRCSRC=NOCRC}
	.SYSCFG1 = 0xFC, // SYSCFG1 {SUT=8MS}
	.CODESIZE = 0x00, // CODESIZE {CODESIZE=User range:  0x0 - 0xFF}
	.BOOTSIZE = 0x00, // BOOTSIZE {BOOTSIZE=User range:  0x0 - 0xFF}
};

#undef LOCKBITS
#define LOCKBITS unsigned long __lock LOCKMEM

LOCKBITS = (unsigned long)0x5CC5C55C; // {KEY=NOLOCK}

static void handle_display_channel1(float channel1_data[],unsigned char mode_chan1);

int main(void) {
    float channel1_data[4] = {0.0,2000.0,0.0,0.0};
//    unsigned char accept1,accept2;
    unsigned char mode_chan1;   //Instant, min, max etc.
    volatile unsigned char k;
    unsigned int t;
    float tmp1,tmp2;

    //Switch Oscillator to 24MHz
    _PROTECTED_WRITE (CLKCTRL.OSCHFCTRLA, CLKCTRL_FRQSEL_24M_gc);
    _PROTECTED_WRITE(CLKCTRL.OSCHFCTRLA, ((CLKCTRL_FRQSEL_24M_gc) | (CLKCTRL_AUTOTUNE_bm)));

    init_ports();
    init_vars();
    init_adc();     //4096mV reference.
    init_uart_232();
    init_uart_usb();
    init_uart_7seg();
    init_timerA();
    sei();      //Enable interrupts

    _delay_ms(10000);           //The display driver boards complete bootup in
                                //approximately 10 seconds.
    display_message((unsigned char *)"SIZECTRL",MESSAGE,LINE1);
    _delay_ms(2500);
    display_message((unsigned char *)VERSION,MESSAGE,LINE1);
    _delay_ms(2500);


    load_programs();
    load_config();
    _delay_ms(1000);
    display_clear(LINE_ALL);
    val_seeded = 0;
    enter_state = NO_LOCK;
    key_release = 0;
    tmp1 = 12.030;
//    while(1){
//        edit_program();
//    }
    while(1){
        mode_chan1 = config.configuration.channel[CHANNEL1].mode;

        while((key_release == 0)&&(data_acquired == 0));
        if(key_release == 1){
            keyboard_handler();
            key_release = 0;
        }
        if(data_acquired == 1){
            data_acquired = 0;
            adc_channel1 = get_adc(CHANNEL1);

            channel1_data[0] = calculate(adc_channel1,CHANNEL1);
            //Seed values for min,max
            if(val_seeded == 0){
                channel1_data[1] = channel1_data[0];
                channel1_data[2] = channel1_data[0];
                val_seeded = 1;
            }
            handle_display_channel1(channel1_data,mode_chan1);
        }

    }
}

static void handle_display_channel1(float channel1_data[],unsigned char mode_chan1){

    unsigned char accept1;
    float difference; //,diff_cmp;

    if(enter_timeout == 1){
        enter_state = NO_LOCK;
    }

    switch(mode_chan1){
    case INSTANT:
            accept1 = check_reading(channel1_data[0],CHANNEL1);
            display_result(channel1_data[0],LINE1,accept1);
        break;
    case MIN:
        if(enter_state == NO_LOCK){
            display_message((unsigned char *)"ENT+STRT",WARNING,LINE1);
        }
        if(enter_state == LOCK_START){
            //Start displaying reading
            if(channel1_data[0] < channel1_data[1]){
                channel1_data[1] = channel1_data[0];
            }
            display_result(channel1_data[1],LINE1,WARNING);
        }
        if(enter_state == LOCK_END){
            //Check accept/reject/rework limits and freeze reading
            accept1 = check_reading(channel1_data[1],CHANNEL1);
            display_result(channel1_data[1],LINE1,accept1);
        }
        break;
    case MAX:
    case TIR:
        if(enter_state == NO_LOCK){
            display_message((unsigned char *)"ENT+STRT",WARNING,LINE1);
        }
        if(enter_state == LOCK_START){
            //Start displaying reading
            if(channel1_data[0] > channel1_data[2]){
                channel1_data[2] = channel1_data[0];
            }
            display_result(channel1_data[2],LINE1,WARNING);
        }
        if(enter_state == LOCK_END){
            //Check accept/reject/rework limits and freeze reading
            accept1 = check_reading(channel1_data[2],CHANNEL1);
            display_result(channel1_data[2],LINE1,accept1);
        }
        break;
    case DIFFERENCE:
        if(enter_state == NO_LOCK){
            display_message((unsigned char *)"ENT+STRT",WARNING,LINE1);
        }
        if(enter_state == LOCK_START){
            //Start displaying reading
            if(channel1_data[0] < channel1_data[1]){
                channel1_data[1] = channel1_data[0];
            }
            if(channel1_data[0] > channel1_data[2]){
                channel1_data[2] = channel1_data[0];
            }
            difference = (channel1_data[2]-channel1_data[1]);
            display_result(difference,LINE1,WARNING);
        }
        if(enter_state == LOCK_END){
            //Check accept/reject/rework limits and freeze reading
            difference = (channel1_data[2]-channel1_data[1]);
            accept1 = check_reading(difference,CHANNEL1);
            display_result(difference,LINE1,accept1);
        }
        break;
    }
}
