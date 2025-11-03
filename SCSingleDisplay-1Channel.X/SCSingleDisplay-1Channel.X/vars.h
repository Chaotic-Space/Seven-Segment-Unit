/*
 * File:   vars.h
 * Author: archis
 *
 * Created on 7 August, 2022, 9:08 AM
 */

#include "defines.h"

#ifndef VARS_H
#define	VARS_H

#ifdef	__cplusplus
extern "C" {
#endif


////Calibration and configuration
    union program_union programs[NUMBER_OF_PROGRAMS];
    union config_union config;
    unsigned char enter_state;
    unsigned char val_seeded = 0;
    
//Keyboard
    volatile unsigned char key;
    volatile unsigned int key_press_time;
    volatile unsigned char key_press;
    volatile unsigned char key_release;
    volatile unsigned int enter_timeout;
    volatile unsigned char enter_time_over;

//Set at end of acquisition of two channels of ADC data
    volatile unsigned char data_acquired;
    volatile unsigned int acquire_data;
    volatile float adc_channel1,adc_channel2;

extern volatile unsigned char kbd_state;
extern volatile unsigned char debounce;
extern volatile unsigned int timeout;
extern volatile unsigned char timeout_over;

extern volatile unsigned long int channel1,channel2;

#ifdef	__cplusplus
}
#endif

#endif	/* VARS_H */

