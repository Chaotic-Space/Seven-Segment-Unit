/*
 * File:   seven_seg.h
 * Author: archis
 *
 * Created on 6 August, 2022, 7:18 AM
 */

#ifndef SEVEN_SEG_H
#define	SEVEN_SEG_H

#ifdef	__cplusplus
extern "C" {
#endif

    enum {LINE_ALL=0x00,LINE1=0x01,LINE2=0x02};

unsigned int crc_modbus(unsigned char *x,unsigned char length);
void display_message(unsigned char *x,char message_type,unsigned char which_display);
int format_reading(unsigned char *ret_x, float y, unsigned char predec,unsigned char postdec);
void display_result(float x,unsigned char display_address,unsigned char accept_reject);
void seven_seg_msg_construct(unsigned char *src, unsigned char *dest, unsigned char blink,\
        unsigned char line,unsigned char colour);
void display_clear(unsigned char which);
void display_raw_readings(void);
void remove_leading_zeroes(unsigned char *x);
void right_justify_print_arr(unsigned char *print_array);
void display_float(float y, unsigned char blink_which, unsigned char line,char *curr_val);
void display_mixed(char *string,void *number,unsigned char type,unsigned char blink_mask,unsigned char message_type,char line,unsigned int digits);
void shift_dp_right(char *arr);
void shift_dp_left(char *arr);
void set_message_type(unsigned char message_type);
void display_uint(unsigned int y, unsigned char blink_which, unsigned char line, char *curr_val);

extern volatile unsigned char key;
extern volatile unsigned int key_press_time;
extern volatile unsigned char key_press;
extern volatile unsigned char key_release;
extern volatile unsigned int timeout;
extern volatile unsigned char timeout_over;

#ifdef	__cplusplus
}
#endif

#endif	/* SEVEN_SEG_H */

