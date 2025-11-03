/*
 * File:   init.h
 * Author: archis
 *
 * Created on 19 May, 2022, 9:48 PM
 */

#ifndef INIT_H
#define	INIT_H

#include "defines.h"

#ifdef	__cplusplus
extern "C" {
#endif

    void init_adc(void);
    void init_ports(void);
    void init_vars(void);
    void init_uart_232(void);
    void init_uart_485(void);
    void init_uart_usb(void);
    void init_uart_7seg(void);
    void init_timerA(void);


#define USART0_BAUD_RATE(BAUD_RATE)     ((float)(64 * F_CPU / (16 * (float)BAUD_RATE)) + 0.5)
#define USART1_BAUD_RATE(BAUD_RATE)     ((float)(64 * F_CPU / (16 * (float)BAUD_RATE)) + 0.5)
#define USART2_BAUD_RATE(BAUD_RATE)     ((float)(64 * F_CPU / (16 * (float)BAUD_RATE)) + 0.5)
#define USART3_BAUD_RATE(BAUD_RATE)     ((float)(64 * F_CPU / (16 * (float)BAUD_RATE)) + 0.5)
#define USART4_BAUD_RATE(BAUD_RATE)     ((float)(64 * F_CPU / (16 * (float)BAUD_RATE)) + 0.5)

    extern union program_union programs[NUMBER_OF_PROGRAMS];
    extern union config_union config;

    extern volatile unsigned char data_acquired;
    extern volatile unsigned int acquire_data;
    extern volatile unsigned char key_press;
    extern volatile unsigned char kbd_state;
    extern unsigned char program_number;
#ifdef	__cplusplus
}
#endif

#endif	/* INIT_H */

