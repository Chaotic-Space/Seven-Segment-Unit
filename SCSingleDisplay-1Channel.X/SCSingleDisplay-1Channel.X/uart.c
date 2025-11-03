
//#include <xc.h>
#include <avr/io.h>
#include "uart.h"
#include "init.h"
#include "defines.h"
#include <util/delay.h>
#include <stdio.h>
//UART_7SEG,NO_UART,UART_232,UART_USB,UART_485
void uart_send_char(unsigned char x, unsigned char which_uart){
    switch(which_uart){
        case UART_7SEG:
                while(!(USART0.STATUS & USART_DREIF_bm)){
                    ;
                }
                USART0.TXDATAL = x;
             //   _delay_ms(70);
            break;
        case UART_232A:
                while(!(USART1.STATUS & USART_DREIF_bm)){
                    ;
                }
                USART1.TXDATAL = x;
            break;
        case UART_232B:
                while(!(USART2.STATUS & USART_DREIF_bm)){
                    ;
                }
                USART2.TXDATAL = x;
            break;
        case UART_USB:
                while(!(USART3.STATUS & USART_DREIF_bm)){
                    ;
                }
                USART3.TXDATAL = x;
            break;
        case UART_485:
            //Add code to control direction line.
                while(!(USART4.STATUS & USART_DREIF_bm)){
                    ;
                }
                USART4.TXDATAL = x;
            break;
        default:
            break;
    }
}

char uart_get_char(unsigned char *x, unsigned int timeout,\
        unsigned char which_uart){
    if(timeout != 0){
        return(-1);
    }
    else {
        return(*x);
    }
}

void uart_send_string(unsigned char *x, unsigned char length,\
        unsigned char which_uart){
    if(length == 0){
        while(*x != 0){
            uart_send_char(*x,which_uart);
            x++;
        }
    }
    if(length > 0){
        while(length != 0){
            uart_send_char(*x,which_uart);
            length--;
            x++;
        }
    }
}

char uart_get_string(unsigned char *x, unsigned char legnth, \
        unsigned int timeout, unsigned char which_uart){
    return(0);
}

void uart_send_float(char *prefix, float x){
#ifdef DEBUG_VAL_PRINTING
    char z[40];
    snprintf(z,sizeof(z)-1,"%f",x);
    uart_send_string((unsigned char *)prefix,0,UART_232A);
    uart_send_string((unsigned char *)z,0,UART_232A);
    uart_send_string((unsigned char *)"\n",0,UART_232A);
#endif
    return;
}

void uart_send_int(char *prefix, int x){
#ifdef DEBUG_VAL_PRINTING
    char z[40];
    snprintf(z,sizeof(z)-1,"%d",x);
    uart_send_string((unsigned char *)prefix,0,UART_232A);
    uart_send_string((unsigned char *)z,0,UART_232A);
    uart_send_string((unsigned char *)"\n",0,UART_232A);
#endif
    return;
}

void uart_send_hexchar(char *prefix, unsigned char x){
#ifdef DEBUG_VAL_PRINTING
    char z[40];
    snprintf(z,sizeof(z)-1,"%x",x);
    uart_send_string((unsigned char *)prefix,0,UART_232A);
    uart_send_string((unsigned char *)z,0,UART_232A);
    uart_send_string((unsigned char *)"\n",0,UART_232A);
#endif
    return;
}

void upload_program(unsigned char prognumber){
    unsigned int x;
    uart_send_int("Program Number: ",prognumber);
    uart_send_float("Specific Value: ",programs[prognumber].program.base_value);
    uart_send_float("Higher Master: ",programs[prognumber].program.upper_master);
    uart_send_float("Lower Master: ",programs[prognumber].program.lower_master);
    uart_send_float("Upper Limit: ",programs[prognumber].program.upper_limit);
    uart_send_float("Lower Limit: ",programs[prognumber].program.lower_limit);

    uart_send_int("ID/OD: ",programs[prognumber].program.id_od);
    for(x = 0; x < NUMBER_OF_CHANNELS; x++){
        uart_send_int("Span: ",programs[prognumber].program.spans[x]);
        uart_send_int("Zero: ",programs[prognumber].program.zeroes[x]);
    }

    uart_send_string((unsigned char *)"-----------------\n",0,UART_232A);
}

void upload_config(void){
    unsigned char i;

    for(i = 0; i < NUMBER_OF_CHANNELS; i++){
        uart_send_int("Channel: ",i);
        uart_send_int("   Program: ",config.configuration.channel[i].program_id);
        uart_send_int("      Mode: ",config.configuration.channel[i].mode);
        uart_send_string((unsigned char *)"-------------------\n",0,UART_232A);
    }

}