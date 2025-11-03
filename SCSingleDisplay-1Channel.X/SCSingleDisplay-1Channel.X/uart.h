/*
 * File:   uart.h
 * Author: archis
 *
 * Created on 24 May, 2022, 2:13 PM
 */

#ifndef UART_H
#define	UART_H

#ifdef	__cplusplus
extern "C" {
#endif

    void uart_send_char(unsigned char x, unsigned char which_uart);
    char uart_get_char(unsigned char *x, unsigned int timeout, unsigned char which_uart);
    void uart_send_string(unsigned char *x, unsigned char length, unsigned char which_uart);
    char uart_get_string(unsigned char *x, unsigned char legnth, \
        unsigned int timeout, unsigned char which_uart);
    void uart_send_int(char *prefix, int x);
    void uart_send_float(char *prefix, float x);
    void uart_send_hexchar(char *prefix, unsigned char x);
    void upload_program(unsigned char prognumber);
    void upload_config(void);
    
enum {UART_7SEG,UART_232A,UART_232B,UART_USB,UART_485};
#ifdef	__cplusplus
}
#endif

#endif	/* UART_H */

