#include <avr/io.h>
#include "defines.h"
#include "seven_seg.h"
#include "uart.h"
#include "user_input.h"
#include "calibrate.h"
#include "load_data.h"
#include "misc.h"
#include <util/delay.h>
#include <stdio.h>
#include <stdlib.h>

#define UINT12_MAX 4096


unsigned int get_master_reading(unsigned char channel){
    unsigned long int a;
    unsigned char k;

    if(get_key_from_user(&k, TIMER_DELAY_10SEC) < 0){       //Timeout
        return(UINT16_MAX);
    }
    if(k != ENTER){
        return(UINT16_MAX);
    }
    a = 0;
    for(k = 0; k < 16; k++){
        a += get_raw_adc(channel);
    }
    a >>= 4;
    return((unsigned int)a);
}

/*
 * For ID/OD:
 * Display master value, wait for user to press enter
 * Display raw readings, wait for user to press enter
 * Store readings value
 * Repeat above three steps for high master
 * Check if difference(masters)/difference(raw readings) > Minimum required count
 * If yes store cal values to EEPROM
 * else display error.
 */

void calibrate_masters(unsigned char channel){
    unsigned long int a = 0;
    unsigned int i;
    unsigned int lower_master,upper_master;
    volatile unsigned char m;
    unsigned int k;
    int span_difference;
    volatile unsigned char z;
    float master_span;
    unsigned int master_span_int;
    char tmp[20];

//    if(verify_passwd() < 0){
//        display_clear(LINE_ALL);
//        return;
//    }
attempt_recal:

    k = (unsigned int)channel+1;
    i = (unsigned int)config.configuration.channel[channel].program_id;      //Find out which program is selected

    snprintf(tmp,sizeof(tmp),"CH%02uPG%02u",k,i);
    display_message((unsigned char *)tmp,MESSAGE,LINE1);            //Display channel number and program number
    _delay_ms(1500);
//    display_message((unsigned char *)"M1+",0,LINE1);           //Display value of master
    display_mixed("LO+",&programs[i].program.lower_master,FLOAT,0x00,WARNING,LINE1,6);

    if(get_key_from_user(&m,TIMER_DELAY_20SEC) != 0){   //Wait for 20 seconds for user to press enter
        display_clear(LINE_ALL);
        return;
    }
    if(m != ENTER){
        display_clear(LINE_ALL);
        return;
    }
//-------------Code to show raw readings and wait for key or timeout------------

    display_clear(LINE1);
    key_press = 0;
    key = 0;
    timeout = TIMER_DELAY_30SEC;
    timeout_over = 0;
    while((key_press != 1)&&(timeout_over != 1)){           //Wait 20 seconds or Key
        a = 0;
        for ( i = 0; i < 64; i++){
            a += (unsigned long)get_raw_adc(channel);
        }
        a >>= 6;
        snprintf((char *)tmp,sizeof(tmp)-1,"%08u",(unsigned int)a);
        remove_leading_zeroes((unsigned char *)tmp);
        display_message((unsigned char *)tmp,WARNING,LINE1);
    }
    if(timeout_over == 1){
        display_clear(LINE_ALL);
        return;
    }
    if(key != ENTER){
        display_clear(LINE_ALL);
        return;
    }

    lower_master = (unsigned int)a;
    uart_send_int("Lower Master: ",lower_master);
    display_message((unsigned char *)"LO++DONE",MESSAGE,LINE1);
    _delay_ms(2000);
//----------------------Now for higher master------------------------
    i = (unsigned int)config.configuration.channel[channel].program_id;      //Find out which program is selected
//    display_message((unsigned char *)"MASTER+2",MESSAGE,LINE1);
    display_mixed("M2+",&programs[i].program.upper_master,FLOAT,0x00,WARNING,LINE1,6);

    if(get_key_from_user(&m,TIMER_DELAY_20SEC) != 0){
        display_clear(LINE_ALL);
        return;
    }
    if(m != ENTER){
        display_clear(LINE_ALL);
        return;
    }
    display_clear(LINE1);
    key_press = 0;
    key = 0;
    timeout = TIMER_DELAY_30SEC;
    timeout_over = 0;
    while((key_press != 1)&&(timeout_over != 1)){
        a = 0;
        for ( i = 0; i < 64; i++){
            a += (unsigned long)get_raw_adc(channel);
        }
        a >>= 6;
        snprintf((char *)tmp,sizeof(tmp)-1,"%08u",(unsigned int)a);
        remove_leading_zeroes((unsigned char *)tmp);
        display_message((unsigned char *)tmp,WARNING,LINE1);
    }
    if(timeout_over == 1){
        display_clear(LINE_ALL);
        return;
    }
    if(key != ENTER){
        display_clear(LINE_ALL);
        return;
    }
    upper_master = (unsigned int)a;
    uart_send_int("Upper Master: ",upper_master);
    display_message((unsigned char *)"HI+DONE",MESSAGE,LINE1);
//upper_master and lower_master contain raw values for Upper and Lower master respectively.
//For ID lower_master > upper_master and for OD upper_master > lower_master
    span_difference = upper_master - lower_master;

    master_span = programs[channel].program.upper_master - programs[channel].program.lower_master;
    if(master_span < 0){
        master_span *= -1;
    }
    master_span *= 1000;
    master_span_int = (unsigned int)master_span;
//    display_mixed("SP",&master_span_int,UINT,0x00,MESSAGE,LINE1,4);
//    _delay_ms(3000);
//    display_mixed("D",&span_difference,UINT,0x00,MESSAGE,LINE1,4);
//    _delay_ms(3000);
#ifdef SPAN_CHECK
    span_difference /= master_span_int;
    if(abs(span_difference) < SCALE_FOR_1MICRON){
        display_message((unsigned char *)"SPAN+ERR",ERROR,LINE_ALL);
        _delay_ms(3000);
        return;
    }
#endif
    i = (unsigned int)config.configuration.channel[channel].program_id;      //Find out which program is selected
    if((programs[i].program.id_od&0x3F) == ID){     //Upper master value must be lower than lower master value
        if(upper_master >= lower_master){
            display_message((unsigned char *)"MSTIDERR",ERROR,LINE_ALL);
            if(get_key_from_user(&z,TIMER_DELAY_10SEC) < 0){
                display_clear(LINE_ALL);
                return;
            }
            if(z != PRE){
                display_clear(LINE_ALL);
                return;
            }
            display_clear(LINE_ALL);
            goto attempt_recal;
        }
    }
    else{   //Upper master value must be higher than lower master value
        if(upper_master <= lower_master){
            display_message((unsigned char *)"MSTODERR",ERROR,LINE_ALL);
            if(get_key_from_user(&z,TIMER_DELAY_10SEC) < 0){
                display_clear(LINE_ALL);
                return;
            }
            if(z != PRE){
                display_clear(LINE_ALL);
                return;
            }
            display_clear(LINE_ALL);
            goto attempt_recal;
        }
    }
    programs[i].program.zeroes[channel] = upper_master;
    programs[i].program.spans[channel] = lower_master;
    programs[i].program.id_od &= ~(0x80 >> channel);        //Declare channel calibrated. Upper two bits of ID_OD decide if channel is callibrated or not.
    save_program_data(i);
    _delay_ms(2500);
    display_clear(LINE_ALL);
}


