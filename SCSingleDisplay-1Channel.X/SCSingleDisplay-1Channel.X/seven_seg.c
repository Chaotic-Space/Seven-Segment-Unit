//#include <xc.h>
#include <avr/io.h>
#include "seven_seg.h"
#include "uart.h"
#include "defines.h"
#include <util/delay.h>
#include "misc.h"
#include "init.h"
#include <stdio.h>
#include <string.h>

#define DISPLAY_DATA_SIZE 14
#define DISPLAY_XMIT_SIZE DISPLAY_DATA_SIZE+3   //Data Size+ Slave ID + CRC16

static void display_dp_process(unsigned char *x);
static void display_raw_cooked_process(unsigned char *x);

union {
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
}display_union;

char print_arr[20];

//Display a ASCII message to 7 segment. Set colours based on message type.
//Only first eight characters of message are displayed.
//Message is parsed and DP is turned on if any decimal point character is
//located.
//Tested. Works

void display_message(unsigned char *x,char message_type,unsigned char which_display){
    unsigned char *c;
    union split_int split_crc;

    display_union.display.slave_address = which_display;
    c = x;

    set_message_type(message_type);
    //Parse message and turn on appropriate decimal point(s)
    display_dp_process(c);
    display_raw_cooked_process(c);
    //Now calculate CRC
    split_crc.tosplit = crc_modbus(&display_union.display_buffer[1],DISPLAY_DATA_SIZE);
    display_union.display_buffer[15] = split_crc.split[1];
    display_union.display_buffer[16] = split_crc.split[0];

//    uart_send_string((unsigned char *)"MESSAGE",0,UART_232A);
//    uart_send_string(&display_union.display_buffer[0],DISPLAY_XMIT_SIZE,UART_232A);
    uart_send_string(&display_union.display_buffer[0],DISPLAY_XMIT_SIZE,UART_7SEG);
    _delay_ms(70);
//    uart_send_string(&display_union.display_buffer[0],DISPLAY_XMIT_SIZE,UART_7SEG);
}


/*
 * Accept a float in y.
 * sprint to internal array ( sign + 7 digits + decimal point )
 * parse through through the array to locate DP.
 * Copy at most 7 digits to x + decimal point based on PreDec and PostDec numbers
 */
void display_result(float y,unsigned char display_address,unsigned char accept_reject){
    char i;

    //Print the float to char array. Print is left justified and will contain a decimal point always.
    for(i = 0; i < sizeof(print_arr); i++){
        print_arr[(unsigned int) i] = 0;
    }
    snprintf(print_arr,(sizeof(print_arr)-1),"%#09.3f",y);
    remove_leading_zeroes((unsigned char *)print_arr);
    display_message((unsigned char *)print_arr,accept_reject,display_address);
}

void display_clear(unsigned char which){
    display_message((unsigned char *)"++++++++",ACCEPT,which);
}


void display_raw_readings(void){
    unsigned long int a,b;
//    unsigned char x[20];
    unsigned char i;

    display_clear(LINE_ALL);
    key_press = 0;
    key = 0;
    timeout = TIMER_DELAY_30SEC;
    timeout_over = 0;
    while((key_press != 1)&&(key != ESC)&&(timeout_over != 1)){
        a = 0;
        for ( i = 0; i < 16; i++){
            a += (unsigned long)get_raw_adc(CHANNEL1);
        }
        a >>= 4;
        snprintf((char *)print_arr,sizeof(print_arr)-1,"%08u",(unsigned int)a);
        remove_leading_zeroes((unsigned char *)print_arr);
        display_message((unsigned char *)print_arr,WARNING,LINE1);
        b = 0;
        for ( i = 0; i < 16; i++){
            b += (unsigned long)get_raw_adc(CHANNEL2);
        }
        b >>= 4;
        snprintf((char *)print_arr,sizeof(print_arr)-1,"%08u",(unsigned int)b);
        remove_leading_zeroes((unsigned char *)print_arr);
        display_message((unsigned char *)print_arr,WARNING,1);
    }

}

/*
 * IF the print_array is not null terminated you are screwed. No sanity checks
 * in this asylum.
 */
void remove_leading_zeroes(unsigned char *print_array){
    unsigned char i = 0;
    unsigned char not_zero_pos;
    unsigned char dp_pos;
    unsigned char dp_pos_inc,not_zero_pos_inc;
    unsigned char sign;
    unsigned char *copy;

    i = 0;
    dp_pos = 0;
    not_zero_pos = 0;
    dp_pos_inc = 1;
    not_zero_pos_inc = 1;
    sign = '+';
    copy = print_array;

    while(*copy != '\0'){
        if(*copy == '.'){
            dp_pos_inc = 0;
            copy++;
            continue;
        }
        if((*copy > '0')&&(*copy <= '9')){
            not_zero_pos_inc = 0;
        }
        if((*copy == '-')||(*copy == '+')){
            sign = *copy;
        }
        copy++;
        dp_pos += dp_pos_inc;
        not_zero_pos += not_zero_pos_inc;
    }

    if(not_zero_pos > dp_pos){
        //Remove till dp_pos-1 and keep the sign
        for(i = 0; i < dp_pos-1; i++){
            *(print_array+i) = '+';
        }
        *(print_array+dp_pos-2) = sign;
    }
    else{
        for(i = 0; i < not_zero_pos-1; i++){
            *(print_array+i) = '+';
        }
        *(print_array+not_zero_pos-1) = sign;
    }
}

void display_uint(unsigned int y, unsigned char blink_which, unsigned char line, char *curr_val){
    unsigned char k;
    int p;

    if((blink_which == 0)||(blink_which > 9)){
        k = 0;
    }
    else{
        k = blink_which;
        k <<= 4;
        k &= 0xF0;
    }

    //Print the float to char array. Print is left justified and will contain a decimal point always.
    //NOTE it is assumed that x and the incoming array have the same size. This is recipe for
    //long term disaster if someone decides to modify the caller.
    k |= REJECT_READING;
    p = snprintf(print_arr,(sizeof(print_arr)-1),"%08u",y);
    p = snprintf(curr_val,(sizeof(print_arr)-1),"%08u",y);
    print_arr[p] = '\0';          //Null terminate the array.
    curr_val[p] = '\0';
    display_message((unsigned char *)print_arr,k,line);
}

void display_float(float y, unsigned char blink_which, unsigned char line, char *curr_val){
    unsigned char k;
    int p;

    if((blink_which == 0)||(blink_which > 9)){
        k = 0;
    }
    else{
        k = blink_which;
        k <<= 4;
        k &= 0xF0;
    }

    //Print the float to char array. Print is left justified and will contain a decimal point always.
    //NOTE it is assumed that x and the incoming array have the same size. This is recipe for
    //long term disaster if someone decides to modify the caller.
    k |= REJECT_READING;
    p = snprintf(print_arr,(sizeof(print_arr)-1),"%#+09.3f",y);
    p = snprintf(curr_val,(sizeof(print_arr)-1),"%#+09.3f",y);
    print_arr[p] = '\0';          //Null terminate the array.
    curr_val[p] = '\0';
    display_message((unsigned char *)print_arr,k,line);
}

/*
 * unsigned int are always 5 digits
 * unsigned chars are always 2 digits
 * floats are always xxxx.xxx
 */
void display_mixed(char *string,void *number,unsigned char type,\
        unsigned char blink_mask,unsigned char message_type ,char line,unsigned int digits){
    float *display_float;
    unsigned int *display_uint;
    int *display_int;
    unsigned char *display_char;
    union split_int split_crc;
    unsigned int dp_pos,index2;
    char *s;
    unsigned char i,j,k;
    int x;
    char pr_arr[20];

    strncpy(print_arr,"+++++++++",10);
    s = string;
    i = 0;

    while(*s != '\0'){
        print_arr[i] = *s;
        s++;
        i++;
    }
    set_message_type(message_type);
    switch(type){
        case UINT:
            display_uint = (unsigned int *)number;
            x = snprintf(pr_arr,sizeof(pr_arr),"%-u",*display_uint);
            if(x >= digits){
                for(j = 0; j != digits; j++){
                    print_arr[i+j] = pr_arr[j];
                }
                print_arr[9] = 0;
            }
            else{
                for(j = 0; j < digits-x; j++){
                    print_arr[i+j] = '0';       //Pad zeroes on left
                }

                for(k = 0;x != 0;k++,x--){
                    print_arr[i+j+k] = pr_arr[k];
                }
            }
            break;
        case INT:
            display_int = (int*)number;
            x = snprintf(pr_arr,sizeof(pr_arr),"%-d",*display_int);
            if(x >= digits){
                for(j = 0; j != digits; j++){
                    print_arr[i+j] = pr_arr[j];
                }
                print_arr[9] = 0;
            }
            else{
                if( x < digits){
                    for(j = 0; j != digits-x; j++){
                        print_arr[i+j] = '0';       //Pad zeroes on left
                    }
                    for(k = 0;x != 0;k++,x--){
                        print_arr[i+j] = pr_arr[k];
                    }
                }
            }
            break;
        case FLOAT:
            display_float = (float *)number;
            x = snprintf(pr_arr,sizeof(pr_arr),"%-9.3f",*display_float);
            for(dp_pos = 0; dp_pos < x; dp_pos++){
                if(pr_arr[dp_pos] == '.')
                    break;
            }
            print_arr[8] = pr_arr[dp_pos+3];
            print_arr[7] = pr_arr[dp_pos+2];
            print_arr[6] = pr_arr[dp_pos+1];    //3 digits after DP copied
            print_arr[5] = pr_arr[dp_pos];      //DP copied

            uart_send_string((unsigned char *)"Before: ",0,UART_232A);
            uart_send_string((unsigned char *)print_arr,9,UART_232A);
            uart_send_int("\nDP POS: ",(unsigned int)dp_pos);

            if(dp_pos > 1){
                dp_pos -= 1;
                for(index2=1;dp_pos != 0; dp_pos--){
                    if(((pr_arr[dp_pos] >= '0' )&&(pr_arr[dp_pos] <= '9'))||(pr_arr[dp_pos] == '-')){
                        print_arr[5-index2] = pr_arr[dp_pos];
                    }
                    else{
                        print_arr[5-index2] = '+';
                    }
                    index2++;
                }
                print_arr[5-index2] = pr_arr[0];   //Only one digit before DP
            }
            else{
                print_arr[4] = pr_arr[0];   //Only one digit before DP
                index2 = 1;
            }

            uart_send_string((unsigned char *)"DIGIT COPY: ",0,UART_232A);
            uart_send_string((unsigned char *)print_arr,9,UART_232A);
            uart_send_char('\n',UART_232A);

            uart_send_string((unsigned char *)"BLANK FILL: ",0,UART_232A);
            uart_send_string((unsigned char *)print_arr,9,UART_232A);
            uart_send_char('\n',UART_232A);

            print_arr[9] = '\0';
            uart_send_char('\n',UART_232A);

            break;
        case CHAR:
            display_char = (unsigned char *)number;
            snprintf(print_arr,sizeof(print_arr),"%s%03u",string,(unsigned int)*display_char);
        default:
            return;
    }

//    uart_send_string((unsigned char *)"SPRINT",0,UART_232A);
//    uart_send_string((unsigned char *)print_arr,0,UART_232A);

    display_union.display.slave_address = line;
    display_union.display.blink_displays = blink_mask;
    display_dp_process((unsigned char *)print_arr);
    display_raw_cooked_process((unsigned char *)print_arr);
    split_crc.tosplit = crc_modbus(&display_union.display_buffer[1],DISPLAY_DATA_SIZE);
    display_union.display_buffer[15] = split_crc.split[1];
    display_union.display_buffer[16] = split_crc.split[0];


    uart_send_string(&display_union.display_buffer[0],DISPLAY_XMIT_SIZE,UART_7SEG);
    _delay_ms(60);



 //   uart_send_char((unsigned char)'\n',UART_232A);
 //   uart_send_string(&display_union.display_buffer[0],DISPLAY_XMIT_SIZE,UART_232A);
}



static void display_dp_process(unsigned char *x){
    unsigned char *c;
    unsigned char j,k;
    c = x;
    j = 0x80;
    k = 0;
    display_union.display.dps_on = 0x00;
    while ( *c != '\0'){
        if(*c == '.'){
            display_union.display.dps_on |= (j >> ((k-1)));
            k--;
        }
        c++;
        k++;
    }
}

static void display_raw_cooked_process(unsigned char *x){
    unsigned char j,k;
    unsigned char *c;

    c = x;
    j = 0x80;
    display_union.display.raw_cooked = 0x00;        //Always look up (ASCII input message)
    while( *c != '\0'){
        if (((*c < '0')&&(*c > ' '))&&(*c != '.')){                //Special characters/punctuation marks etc. Need to display as raw
            display_union.display.raw_cooked |= j;
        }
        if( *c != '.' ){
            j >>= 1;
        }
        c++;
    }

    c = x;
    j = 0x80;
//    for(k = 0; k < 8; k++){
//        display_union.display.data[k] = 'Q';        //Anything that translates to a blank on the display
//    }
    k = 0;
    while(*c != '\0'){
        if(*c == '.'){
            c++;
            continue;
        }
        else{
            if((display_union.display.raw_cooked & j) == j){      //Implement lookup here
                switch(*c){
                    case '-':
                        display_union.display.data[k] = 0x80;   //G segment ON == - sign
//                        if((display_union.display.blink_dps &j)==j)
//                           display_union.display.data[k] |= j;      //Need to take care if Decimal point is on with - sign on same display.
                        break;
                    case '.':
                        display_union.display.data[k] = 0x20;   //Turn on Decimal point
                        break;
                    default:
                        display_union.display.data[k] = 0x00;
                        break;
                }
            }
            else {
                display_union.display.data[k] = *c;
            }
            k++;
            c++;
        }
        j >>= 1;
    }
 //   uart_send_string((unsigned char *)display_union.display.data,sizeof(display_union.display.data),UART_232A);
}

void set_message_type(unsigned char message_type){
    unsigned char j;

        switch(message_type){
        case ACCEPT_READING:
            display_union.display.green_on = 0xFF;
            display_union.display.red_on = 0x00;
            display_union.display.blink_displays = 0x00;    //
            break;
        case REJECT_READING:
            display_union.display.green_on = 0x00;
            display_union.display.red_on = 0xFF;
            display_union.display.blink_displays = 0x00;
            break;
        case REWORK_READING:
            display_union.display.green_on = 0xFF;
            display_union.display.red_on = 0xFF;
            display_union.display.blink_displays = 0x00;
            break;
        case ERROR:
            display_union.display.green_on = 0x00;
            display_union.display.red_on = 0xFF;
            display_union.display.blink_displays = 0x00;
            break;
        case WARNING:
            display_union.display.green_on = 0xFF;
            display_union.display.red_on = 0xFF;
            display_union.display.blink_displays = 0x00;
            break;
        case MESSAGE:
            display_union.display.green_on = 0xFF;
            display_union.display.red_on = 0x00;
            display_union.display.blink_displays = 0x00;
            break;
        default:    //Custom message type
            j = (message_type & 0xF0) >> 4;
            if( j != 0 )
                display_union.display.blink_displays = 0x80 >> j;
            else
                display_union.display.blink_displays = 0x00;

            j = (message_type & 0x0F);
            display_union.display.green_on = 0xFF;
            display_union.display.red_on = 0x00;
            if(j == ACCEPT_READING){
                display_union.display.green_on = 0xFF;
                display_union.display.red_on = 0x00;
            }
            if(j == REWORK_READING){
                display_union.display.green_on = 0xFF;
                display_union.display.red_on = 0xFF;
            }
            if(j == REJECT_READING){
                display_union.display.green_on = 0x00;
                display_union.display.red_on = 0xFF;
            }
            break;
    }
}