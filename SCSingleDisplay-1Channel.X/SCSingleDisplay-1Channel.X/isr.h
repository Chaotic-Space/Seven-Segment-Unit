/*
 * File:   isr.h
 * Author: archis
 *
 * Created on 18 August, 2022, 9:24 AM
 */

#ifndef ISR_H
#define	ISR_H

#ifdef	__cplusplus
extern "C" {
#endif



#define KBD_DEBOUNCE 5      //With 5mS interrupt this will be 50 mS

static void read_row_col(volatile unsigned char *row, volatile unsigned char *col);
static void set_col_scan_config(void);
static void set_row_scan_config(void);

    volatile unsigned long int channel1,channel2;

    volatile unsigned char debounce;
    volatile unsigned char kbd_state;

    volatile unsigned int timeout;
    volatile unsigned char timeout_over;

extern volatile unsigned char key;
extern volatile unsigned int key_press_time;
extern volatile unsigned char key_press;
extern volatile unsigned char key_release;
extern volatile float adc_channel1,adc_channel2;
extern volatile unsigned char data_acquired;
extern volatile unsigned int acquire_data;
extern volatile unsigned int enter_timeout;
extern volatile unsigned char enter_time_over;
extern unsigned char enter_state;

#ifdef	__cplusplus
}
#endif

#endif	/* ISR_H */

