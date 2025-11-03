/*
 * File:   user_input.h
 * Author: archis
 *
 * Created on 28 August, 2022, 9:56 PM
 */

#ifndef USER_INPUT_H
#define	USER_INPUT_H

#ifdef	__cplusplus
extern "C" {
#endif

    extern volatile unsigned char key;
    extern volatile unsigned char key_press;
    extern volatile unsigned char key_release;
    extern volatile unsigned int key_press_time;
    extern volatile unsigned int timeout;
    extern volatile unsigned char timeout_over;

union user_input_display{
    struct display {
        unsigned char slave_address;
        unsigned char blink_displays;
        unsigned char blink_dps;
        unsigned char dps_on;
        unsigned char red_on;
        unsigned char green_on;
        unsigned char raw_cooked;
        unsigned char data[8];
        unsigned int crc;
    }display;
    unsigned char display_buffer[17];
};

char get_float_from_user(float init_value, float *return_value, unsigned int timeout, unsigned char which_line);
signed char get_key_from_user(volatile unsigned char *key_return,unsigned int key_timeout);
void increment_digit_in_array(char *x, unsigned char which_digit);
unsigned char decrement_digit_in_array(char *x, unsigned char which_digit);
void shift_dp_right(char *x);
void shift_dp_left(char *x);
void display_update(char *return_float,unsigned char current_digit, unsigned char which_line);
signed char verify_passwd(void);
signed char set_passwd(void);
void select_program_for_channel(void);
void edit_program_for_channel(void);


extern union program_union programs[NUMBER_OF_PROGRAMS];
extern union config_union config;

#ifdef	__cplusplus
}
#endif

#endif	/* USER_INPUT_H */

