//#include "vars.h"
#include <avr/io.h>
#include "defines.h"
#include "user_input.h"
#include "misc.h"
#include "seven_seg.h"
#include "uart.h"
#include "calibrate.h"
#include "load_data.h"
#include <stdio.h>

unsigned int crc_modbus(unsigned char *x,unsigned char length){
  unsigned int crc = 0xFFFF;
  unsigned char pos,i;
  if(length == 0){
    return(0);
  }

  for (pos = 0; pos < length; pos++) {
    crc ^= *x;          //(UInt16)buf[pos];          // XOR byte into least sig. byte of crc
    x++;
    for (i = 8; i != 0; i--) {    // Loop over each bit
      if ((crc & 0x0001) != 0) {      // If the LSB is set
        crc >>= 1;                    // Shift right and XOR 0xA001
        crc ^= 0xA001;
      }
      else {
        crc >>= 1;                    // Just shift right
      }                            // Else LSB is not set
    }
  }
  // Note, this number has low and high bytes swapped, so use it accordingly (or swap bytes)
  return crc;
}

/*
 * Perform calculations for two channels.
 * ((reading-zero)*(high_master_val-low_master_val))/(span - zero)
 */
float calculate(float reading,unsigned char channel){
    float slope,intercept,component_value;
    float lower_master,upper_master;
    unsigned int zero,span;
    unsigned char i;

    if(channel == CHANNEL1)
        uart_send_float("Reading: ",reading);

    //Get channel's program association
    i = config.configuration.channel[channel].program_id;

    zero = programs[i].program.zeroes[channel];
    span = programs[i].program.spans[channel];

    if(channel == CHANNEL1){
        uart_send_int("Span: ",span);
        uart_send_int("zero: ",zero);
    }

    lower_master = programs[i].program.lower_master;
    upper_master = programs[i].program.upper_master;

    slope = (float)((float)span - (float)zero);
    if(channel == CHANNEL1)
        uart_send_float("Slope: ",slope);

    slope /= lower_master - upper_master;
    if(channel == CHANNEL1)
        uart_send_float("Slope/dMasters: ",slope);

    intercept = (float)span - (float)(slope * lower_master);
    if(channel == CHANNEL1)
        uart_send_float("Intercept: ",intercept);

    component_value = (reading - intercept)/slope;
    if(channel == CHANNEL1)
        uart_send_float("Value: ",component_value);
    return(component_value);
}

/*
 * Compare value with Upper limit and Lower Limit from configuration structure.
 * For ID:
 *  If value > higher limit REJECT
 *  If higher limit > value < lower limit ACCEPT_READING
 *  If value < lower limit REWORK_READING
 */
unsigned char check_reading(float value, unsigned char channel){
    unsigned char i;
    float upper_limit,lower_limit;

    i = config.configuration.channel[channel].program_id;

    upper_limit = programs[i].program.upper_limit;
    lower_limit = programs[i].program.lower_limit;

    if((programs[channel].program.id_od & 0x03) == ID){
        if((value < upper_limit)&&\
                (value > lower_limit)){
            return(ACCEPT_READING);
        }
        if(value > upper_limit){
            return(REJECT_READING);
        }
        if(value < lower_limit){
            return(REWORK_READING);
        }
    }
    else{
        if((value < upper_limit)&&\
                (value > lower_limit)){
            return(ACCEPT_READING);
        }
        if(value > upper_limit){
            return(REWORK_READING);
        }
        if(value < lower_limit){
            return(REJECT_READING);
        }
    }

    return(REJECT_READING);
}

float get_adc(unsigned char channel){
    unsigned char i;
    float accumulation;

    switch(channel){
        case CHANNEL1:
                ADC0.MUXPOS = 20;     //AIN3.
            break;
        case CHANNEL2:
                ADC0.MUXPOS = 20;     //AIN3.
            break;
        default:
            return(-1);
    }
    accumulation = 0.0;
    for(i = 0; i < 64; i++){
        ADC0.COMMAND = ADC_STCONV_bm;
        while((ADC0.INTFLAGS & ADC_RESRDY_bm) != ADC_RESRDY_bm);    //Wait till conversion completes
        accumulation += (ADC0.RES >> 4);
    }
    accumulation /= 64;
    return(accumulation);
}

unsigned int get_raw_adc(unsigned char channel){
    unsigned int i;
    switch(channel){
        case CHANNEL1:
                ADC0.MUXPOS = 20;     //AIN3. Will be changed in read_sensor
            break;
        case CHANNEL2:
                ADC0.MUXPOS = 20;     //AIN3. Will be changed in read_sensor
            break;
        default:
            return(-1);
    }
    ADC0.COMMAND = ADC_STCONV_bm;
    while((ADC0.INTFLAGS & ADC_RESRDY_bm) != ADC_RESRDY_bm);    //Wait till conversion completes
    i = ADC0.RES;
    i >>= 4;
    return(i);
}

void keyboard_handler(void){
    volatile unsigned char k;
    switch(key)
    {
        case ENTER:
            switch(enter_state){
                case NO_LOCK:
                    enter_state = LOCK_START;
                    enter_timeout = TIMER_DELAY_10SEC;
                    enter_time_over = 0;
                break;
                case LOCK_START:
                    enter_state = LOCK_END;
                    enter_timeout = 0;
                break;
                case LOCK_END:
                    enter_state = NO_LOCK;
                    enter_timeout = 0;
                    enter_time_over = 1;
                    val_seeded = 0;
                break;
            }
            break;
        case ESC:
            if(key_press_time > LONG_PRESS_TIME){
                set_channel_mode();
            }
            else{
                if(get_key_from_user(&k,TIMER_DELAY_3SEC)<0){
                    return;
                }
                if(k == DOWN){
                    display_raw_readings();
                }
            }
            break;
        case DOWN:
            if(key_press_time > LONG_PRESS_TIME){
                display_raw_readings();
            }
            break;
        case RIGHT:
            if(key_press_time > LONG_PRESS_TIME){
                set_passwd();
            }
            break;
        case MST2:
//            if(key_press_time > LONG_PRESS_TIME){
//                calibrate_masters(CHANNEL2);
//            }
            break;
        case MST1:
//            if(key_press_time > LONG_PRESS_TIME){
                calibrate_masters(CHANNEL1);
//            }
            break;
        case SET:
//            if(key_press_time > LONG_PRESS_TIME){
                edit_program();
//            }
            break;
        case PRE:
            if(key_press_time > LONG_PRESS_TIME){
                select_program_for_channel();
            }
            else{
                view_program_data();
            }
            break;
        default:
            break;
    }
    key_press = 0;
    key_release = 0;
    key_press_time = 0;
}
