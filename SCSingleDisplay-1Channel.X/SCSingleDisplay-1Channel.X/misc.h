/*
 * File:   misc.h
 * Author: archis
 *
 * Created on 7 August, 2022, 7:35 PM
 */

#ifndef MISC_H
#define	MISC_H

#ifdef	__cplusplus
extern "C" {
#endif

unsigned int crc_modbus(unsigned char *x,unsigned char length);
float calculate(float reading,unsigned char channel);
unsigned char check_reading(float value, unsigned char channel);

float get_adc(unsigned char channel);
unsigned int get_raw_adc(unsigned char channel);
void keyboard_handler(void);
void print_config(void);
void print_cal(void);

    extern union program_union programs[NUMBER_OF_PROGRAMS];
    extern union config_union config;

    extern volatile unsigned char key;
    extern volatile unsigned int key_press_time;
    extern volatile unsigned char key_press;
    extern volatile unsigned char key_release;
    extern unsigned char mode;
    extern unsigned char enter_state;
    extern volatile unsigned int enter_timeout;
    extern volatile unsigned char enter_time_over;
    extern unsigned char val_seeded;
#ifdef	__cplusplus
}
#endif

#endif	/* MISC_H */

