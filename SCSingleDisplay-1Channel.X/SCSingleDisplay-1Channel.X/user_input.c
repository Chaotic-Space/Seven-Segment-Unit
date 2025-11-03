#include <avr/io.h>


#include "defines.h"
#include "user_input.h"
#include "load_data.h"
#include "uart.h"
#include "seven_seg.h"
#include <util/delay.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * Get float input from user.
 *
 * Keys:
 * 1) Down arrow to decrement number at curent cursor location
 * 2) Pre followed by Down arrow to increment number at current cursor location
 * 3) Enter to accept number
 * 4) Esc to return -1 and not accept number
 *
 * Steps:
 * A) Display current value as passed to the function by caller.
 * B) Wait for user input (indefinitely if timeout passed is 0 else till timeout)
 * C) Wait for appropriate key/key-sequence as defined above
 * D) Modify number displayed on number and goto C
 * E) IF ENTER is pressed put number in passed pointer and return 0
 *    IF ESC is pressed return -1 and return NULL in pointer.
 *
 * Arguments:
 * Initial value for display
 * Pointer to location to store return value (float)
 * Timeout in mS (0 for no timeout)
 *
 */

char get_float_from_user(float init_value, float *return_value, unsigned int timeout, unsigned char which_line){
    char x;
    volatile unsigned char k;
    unsigned char current_digit = 1;
    char return_float[20];
    float curr_val;
    unsigned char beyond_dp = 0;

    curr_val = init_value;
    display_float(curr_val,current_digit,which_line,return_float);
    while(1){
        display_update(return_float,current_digit,which_line);
        x = get_key_from_user(&k,timeout);
        if( x < 0){
            *return_value = curr_val;
            return(-1);         //User did not operate in time
        }
        switch(k){
            case ENTER:
                sscanf(return_float,"%f",&curr_val);
                *return_value = curr_val;
                return(0);
                break;
            case ESC:
                *return_value = init_value;
                return(-1);     //If ESC is pressed any time then simply exit
                break;
            case DOWN:
                decrement_digit_in_array(return_float,current_digit+beyond_dp);
                break;
            case RIGHT:
                current_digit++;
                if(return_float[current_digit] == '.')
                    beyond_dp = 1;
                if(current_digit == 10){
                    beyond_dp = 0;
                    current_digit = 1;
                }
                display_update(return_float,0,which_line);
                break;
            case MST2:
                break;
            case MST1:
                break;
            case SET:
                if(*return_float == '-'){
                    *return_float = '+';
                }
                else{
                    *return_float = '-';
                }

                break;
            case PRE:
                x = get_key_from_user(&k,TIMER_DELAY_10SEC);
                if(x < 0){
                    continue;
                }
                else{
                    if(k == DOWN){     //Preset and down == UP
                        increment_digit_in_array(return_float,current_digit+beyond_dp);
                        display_update(return_float,0,which_line);
                    }
                   // if(k == RIGHT){
                   //     shift_dp_right(return_float);
                    //}
                    //if(k == SET){
                    //    shift_dp_left(return_float);
//                    }
                }
                break;
            default:
                return(-1);             //Should never come to this point
                break;
        }
     //   display_update(return_float,current_digit,which_line);
    }
    return(0);
}


void display_update(char *return_float,unsigned char current_digit, unsigned char which_line){
    unsigned char j;
    if((current_digit == 0)||(current_digit > 9)){
        j = 0;
    }
    else{
        j = current_digit;
        j <<= 4;
        j &= 0xF0;
    }
    j |= REJECT_READING;
    display_message((unsigned char *)return_float,j,which_line);
}
/*
 * Wait for 2 seconds or user specified timeout.
 * If timeout then set key_return to 0xff and return -1
 * If key pressed within timeout then return 0 and set key_return to key.
 */
signed char get_key_from_user(volatile unsigned char *key_return,unsigned int key_timeout){

    unsigned int t1;
    if(key_timeout == 0){
        t1 = TIMER_DELAY_2SEC;      //Approximately 2 seconds
    }
    else{
        t1 = key_timeout;
    }

    key_release = 0;
    timeout_over = 0;
    timeout = t1;
    key_press = 0;
    while((key_press == 0)&&(timeout_over==0)); //wait for key press or timeout
    if(timeout_over == 1){
        *key_return = 0xFF;
        return(-1);
    }
    else{
        while(key_release != 1);                //Wait for key_release
        *key_return = key;
        key_release = 0;
        key_press = 0;
        return(0);
    }

}

/*
 * It is the caller's responsibility to make sure that specified digit does
 * not index beyond the array's extents.
 */
void increment_digit_in_array(char *x, unsigned char which_digit){
    unsigned char a;

    a = *(x+which_digit);

    if((a < '0')||(a > '9')){
        return;
    }
    switch(a){
        case '9':
            a = '0';
            break;
        default:
            a += 1;
            break;
    }
    *(x+which_digit) = a;
    uart_send_string((unsigned char *)"DEC:",0,UART_232A);
    uart_send_string((unsigned char *)x,0,UART_232A);
    uart_send_char('\n',UART_232A);
}

/*
 * It is the caller's responsibility to make sure that specified digit does
 * not index beyond the array's extents.
 */
unsigned char decrement_digit_in_array(char *x, unsigned char which_digit){
    unsigned char a;

    a = *(x+which_digit);
    if(a == '.'){
        which_digit++;
        a = *(x+which_digit);
    }
    if((a < '0')||(a > '9')){
        return(which_digit);
    }
    switch(a){
        case '0':
            a = '9';
            break;
        default:
            a -= 1;
            break;
    }
    *(x+which_digit) = a;
    return(which_digit);

    uart_send_string((unsigned char *)"DEC:",0,UART_232A);
    uart_send_string((unsigned char *)x,0,UART_232A);
    uart_send_char('\n',UART_232A);
}

void shift_dp_right(char *x){
    unsigned char dp_pos;

    for(dp_pos = 0; dp_pos <= 8; dp_pos++){
        if(*(x+dp_pos) == '.'){
            break;
        }
    }
    uart_send_int("DP_POS",(unsigned int)dp_pos);
    uart_send_char('\n',UART_232A);
    if(dp_pos >= 8)
        return;

    *(x+dp_pos) = *(x+dp_pos+1);
    *(x+dp_pos+1) = '.';
}

void shift_dp_left(char *x){
    unsigned char dp_pos;

    for(dp_pos = 0; dp_pos <= 8; dp_pos++){
        if(*(x+dp_pos) == '.'){
            break;
        }
    }
    uart_send_int("DP_POS",(unsigned int)dp_pos);
    uart_send_char('\n',UART_232A);
    if(dp_pos < 1)
        return;

    *(x+dp_pos) = *(x+dp_pos-1);
    *(x+dp_pos-1) = '.';
}


signed char verify_passwd(void){
    unsigned char password[PASSWORD_LENGTH];
    unsigned char display_passwd[PASSWORD_LENGTH];
    volatile unsigned char k;
    unsigned int i;
    signed char r;
    unsigned char blink = 0x80;

    display_clear(LINE_ALL);
    display_message((unsigned char *)"PASSWD++",WARNING,LINE1);
//    display_message((unsigned char *)"",ERROR,LINE2);
    for(i = 0; i < PASSWORD_LENGTH; i++){
        display_passwd[i] = '+';
    }
    display_passwd[0] = '-';

    i = 0;
    while(1){
        r = get_key_from_user(&k,TIMER_DELAY_10SEC);
        if(i == 0){
            display_clear(LINE1);
        }
        //uart_send_int("GETKEY VRFY: ",r);
        if(r != 0){
          //uart_send_string((unsigned char *)"VRFY TIMEOUT\n",0,UART_232A);
            return(-1);
        }
        display_passwd[i] = '-';
        display_message(display_passwd,WARNING,LINE1);
        password[i] = k;
        blink >>= 1;
        i++;
        if(i == 8){
            break;
        }
    }
    for(i = 0; i < 8; i++){
        if(password[i] != config.configuration.passwd[i]){
            display_clear(LINE_ALL);
            return(-1);
        }
    }
    display_clear(LINE_ALL);
    return(0);
}


signed char set_passwd(void){
    unsigned int i;
    volatile unsigned char k;
    signed char r;
    unsigned char display_passwd[PASSWORD_LENGTH];
    unsigned char password[PASSWORD_LENGTH];

    r = verify_passwd();
    if(r != 0){
        display_message((unsigned char *)"PWD++ERR",ERROR,LINE_ALL);
        _delay_ms(2000);
        display_clear(LINE_ALL);
        return(-1);
    }

    display_clear(LINE_ALL);
    for(i = 0; i < PASSWORD_LENGTH; i++){
        display_passwd[i] = '+';
    }

    display_message((unsigned char *)"NEW++PWD",WARNING,LINE1);
    i = 0;
    while(1){
        r = get_key_from_user(&k,TIMER_DELAY_10SEC);
        if(r != 0){
            return(-1);
        }
        display_passwd[i] = '-';
        if(i == 0){
            display_clear(LINE1);
        }
        display_message(display_passwd,WARNING,LINE1);

        password[i] = k;
        uart_send_char(k,UART_232A);
        uart_send_char(password[i],UART_232A);
        i++;
        if(i == 8){
            break;
        }
    }

    uart_send_string((unsigned char *)"NEW PWD:",0,UART_232A);
    uart_send_string((unsigned char *)password,PASSWORD_LENGTH,UART_232A);

    display_message((unsigned char *)"SAVE+PWD",ERROR,LINE1);       //Ask user to save password or not
    r = get_key_from_user(&k,TIMER_DELAY_20SEC);
    if(r != 0){
        return(-1);
    }
    if(k != ENTER){
        return(-1);
    }
    for(i = 0; i < PASSWORD_LENGTH; i++){
        config.configuration.passwd[i] = password[i];       //Copy new password to config
    }

    uart_send_string((unsigned char *)"SAVING:",0,UART_232A);
    uart_send_string(config.configuration.passwd,PASSWORD_LENGTH,UART_232A);
    uart_send_char((unsigned char)'\n',UART_232A);

    save_new_config();
    display_clear(LINE_ALL);
    return(0);
}

char get_uint_from_user(unsigned int init_value, unsigned int *return_value, unsigned int timeout, unsigned char which_line){
    char x;
    volatile unsigned char k;
    unsigned char current_digit = 1;
    char return_uint[20];
    unsigned int curr_val;
    unsigned char beyond_dp = 0;

    curr_val = init_value;
    display_uint(curr_val,current_digit,which_line,return_uint);
    while(1){
        x = get_key_from_user(&k,timeout);
        if( x < 0){
            *return_value = curr_val;
            return(-1);         //User did not operate in time
        }
        switch(k){
            case ENTER:
                sscanf(return_uint,"%u",&curr_val);
                *return_value = curr_val;
                return(0);
                break;
            case ESC:
                *return_value = init_value;
                return(-1);     //If ESC is pressed any time then simply exit
                break;
            case DOWN:
                decrement_digit_in_array(return_uint,current_digit+beyond_dp);
                break;
            case RIGHT:
                current_digit++;
                if(return_uint[current_digit] == '.')
                    beyond_dp = 1;
                if(current_digit == 10){
                    beyond_dp = 0;
                    current_digit = 1;
                }
                break;
            case MST2:
                break;
            case MST1:
                break;
            case SET:
                break;
            case PRE:
                x = get_key_from_user(&k,TIMER_DELAY_10SEC);
                if(x == -1){
                    continue;
                }
                else{
                    if(k == DOWN){     //Preset and down == UP
                        increment_digit_in_array(return_uint,current_digit+beyond_dp);
                    }
                    if(k == RIGHT){
                        shift_dp_right(return_uint);
                    }
                    if(k == SET){
                        shift_dp_left(return_uint);
                    }
                }
                break;
            default:
                return(-1);             //Should never come to this point
                break;
        }
        display_update(return_uint,current_digit,which_line);
    }
    return(0);
}

void select_program_for_channel(void){
    unsigned int channel = 1;
    unsigned int program;
    volatile unsigned char k;
    unsigned char edit = 0;

    if(verify_passwd() != 0){
        display_message((unsigned char *)"PWD++ERR",ERROR,LINE_ALL);
        _delay_ms(2000);
        display_clear(LINE_ALL);
        return;
    }

    while(1){
        program = (unsigned int)config.configuration.channel[channel-1].program_id;
        display_mixed("CH++++",&channel,UINT,0x00,MESSAGE,LINE1,2);
        if(get_key_from_user(&k,TIMER_DELAY_10SEC)<0){
            display_clear(LINE_ALL);
            return;
        }
        display_mixed("SET+++",&program,UINT,0x00,WARNING,LINE1,2);
        if(get_key_from_user(&k,TIMER_DELAY_10SEC)<0){
            display_clear(LINE_ALL);
            return;
        }
        if(k == PRE){
            channel++;
            if(channel > NUMBER_OF_CHANNELS){
                channel = 1;
            }
        }
        if(k == ENTER){
            break;
        }
        if(k == ESC){
            display_clear(LINE_ALL);
            return;
        }
    }

    while(1){
        if(get_key_from_user(&k,TIMER_DELAY_10SEC) < 0){
            display_clear(LINE_ALL);
            return;
        }
        switch(k){
            case ENTER:
                if(edit == 0){
                    display_mixed("SET+++",&program,UINT,0x00,ERROR,LINE1,2);
                    edit = 1;
                }
                else{
                    display_mixed("SET+++",&program,UINT,0x00,WARNING,LINE1,2);
                    if(get_key_from_user(&k,TIMER_DELAY_10SEC) < 0){
                        display_clear(LINE_ALL);
                        return;
                    }
                    if(k != ENTER){
                        display_clear(LINE_ALL);
                        return;
                    }
                    config.configuration.channel[channel-1].program_id = (unsigned char)program;
                    save_new_config();
                    display_message((unsigned char *)"CONF+SAV",MESSAGE,LINE1);
                    _delay_ms(1000);
                    display_clear(LINE_ALL);
                    return;
                }
                break;
            case DOWN:
                if(edit == 1){
                    program++;
                    if(program == NUMBER_OF_PROGRAMS){
                        program = 0;
                    }
                    display_mixed("SET+++",&program,UINT,0x00,ERROR,LINE1,2);
                }
                break;

        }
    }
    //Select mode
    _delay_ms(2000);
    display_clear(LINE_ALL);
}