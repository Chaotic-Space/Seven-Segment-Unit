//#include <xc.h>
#include <avr/io.h>
#include <avr/eeprom.h>
#include <stdio.h>
#include "defines.h"
#include "load_data.h"
#include "uart.h"
#include "misc.h"
#include "user_input.h"
#include "seven_seg.h"
#include <util/delay.h>

static void show_program_element(unsigned char program_element, unsigned char channel);
enum {ID_OD,BASE_VALUE,UPPER_MASTER,LOWER_MASTER,UPPER_LIMIT,LOWER_LIMIT,ZERO,SPAN,PGM,MODE,DONE};

void load_programs(void){
    unsigned int check_crc;
    unsigned int i;
//    union split_int crc;

    display_clear(LINE_ALL);
    display_message((unsigned char *)"LD++SETS",MESSAGE,LINE1);
    _delay_ms(1500);
    for(i = 0; i < NUMBER_OF_PROGRAMS; i++){
        while(!eeprom_is_ready());
        eeprom_read_block(programs[i].program_bytes,(void *)PROGRAM_DATA_ADDRESS+(i*sizeof(programs[i].program_bytes)),sizeof(programs[i].program_bytes));
        check_crc = crc_modbus((unsigned char *)programs[i].program_bytes,sizeof(programs[i].program_bytes)-2);

        if(check_crc != programs[i].program.crc16){
            display_clear(LINE_ALL);
            display_message((unsigned char *)"WAIT++++",REJECT_READING,LINE1);
            load_default_program(i);
        }
        else{
            continue;
        }
    }
    _delay_ms(2000);

}

void load_default_program(unsigned char which){
//    union split_int crc;
    unsigned int i;

    programs[which].program.base_value = 20.000;
    programs[which].program.lower_master = 19.980;
    programs[which].program.upper_master = 20.020;
    programs[which].program.lower_limit = 19.990;
    programs[which].program.upper_limit = 20.010;
    programs[which].program.id_od = (ID | CHAN1_UNCAL | CHAN2_UNCAL);   //Indicate this program is not calibrated for both channels
    for(i = 0; i < NUMBER_OF_CHANNELS;i++){
        programs[which].program.zeroes[i] = 2000;
        programs[which].program.spans[i] = 4000;
    }
    programs[which].program.crc16 = crc_modbus((unsigned char *)programs[which].program_bytes,sizeof(programs[which].program_bytes)-2);

    uart_send_int("DEFLOAD:",which);
    eeprom_write_block(programs[which].program_bytes,(void *)PROGRAM_DATA_ADDRESS+(which*sizeof(programs[which].program_bytes)),\
            sizeof(programs[which].program_bytes));
    eeprom_busy_wait();
}

void load_config(void){
    unsigned int check_crc;

    display_clear(LINE_ALL);
    display_message((unsigned char *)"LD++CONF",MESSAGE,LINE1);
    _delay_ms(1500);
    while(!eeprom_is_ready());
    eeprom_read_block(config.configuration_bytes,(void *)CONFIGURATION_DATA_ADDRESS,sizeof(config.configuration_bytes));
    check_crc = crc_modbus(config.configuration_bytes,sizeof(config.configuration_bytes)-2);

    if(check_crc != config.configuration.crc16){
        display_clear(LINE_ALL);
        display_message((unsigned char *)"WAIT++++",REJECT_READING,LINE1);
        load_default_config();
    }
}

void load_default_config(void){
    unsigned int i;
    unsigned char key_seq[] = {PRE,SET,RIGHT,DOWN,MST1,MST2,PRE,SET};
    for(i = 0; i < NUMBER_OF_CHANNELS;i++){
        config.configuration.channel[i].program_id = 0;
        config.configuration.channel[i].mode = INSTANT;
    }
    for(i = 0; i < 8; i++){
        config.configuration.passwd[i] = key_seq[i];
    }
    i = crc_modbus(config.configuration_bytes,sizeof(config.configuration_bytes)-2);
    config.configuration.crc16 = i;
    eeprom_write_block(config.configuration_bytes,(void *)CONFIGURATION_DATA_ADDRESS,sizeof(config.configuration_bytes));
    eeprom_busy_wait();
}


void save_new_config(void){
    config.configuration.crc16 = crc_modbus(config.configuration_bytes,sizeof(config.configuration_bytes)-2);
    eeprom_write_block(config.configuration_bytes,(void *)CONFIGURATION_DATA_ADDRESS,sizeof(config.configuration_bytes));
    eeprom_busy_wait();
}

void save_program_data(unsigned char which_program){
    unsigned int eeprom_address;
    unsigned int crc;

    eeprom_address = PROGRAM_DATA_ADDRESS;
    eeprom_address += (SIZE_PROGRAM * which_program);
    uart_send_int("SAVING TO: ",eeprom_address);

    crc = crc_modbus((unsigned char *)programs[which_program].program_bytes,sizeof(programs[which_program].program_bytes)-2);
    programs[which_program].program.crc16 = crc;

    eeprom_busy_wait();
    eeprom_write_block(programs[which_program].program_bytes,(void *)PROGRAM_DATA_ADDRESS+(which_program*sizeof(programs[which_program].program_bytes)),\
            sizeof(programs[which_program].program_bytes));
    eeprom_busy_wait();

}


void view_program_data(void){
    unsigned int channel = 1;
    volatile unsigned char k;
    unsigned char program_element = ID_OD;
    display_clear(LINE_ALL);
    while(1){
            display_mixed("CHAN++",&channel,UINT,0x00,MESSAGE,LINE1,2);
            if(get_key_from_user(&k,TIMER_DELAY_20SEC) != 0){
                display_clear(LINE_ALL);
                return;
            }

            switch(key){
                case DOWN:
                    show_program_element(program_element,channel);
                    program_element++;
                    if(program_element == DONE){
                        _delay_ms(1000);
                        display_clear(LINE_ALL);
                        return;
                    }
                    break;
                case PRE:
                    channel++;
                    program_element = ID_OD;
                    if(channel > NUMBER_OF_CHANNELS){
                        display_clear(LINE_ALL);
                        return;
                    }
                    break;
                default:
                    display_clear(LINE_ALL);
                    return;
                    break;
            }
        }
    display_clear(LINE_ALL);
}

static void show_program_element(unsigned char program_element, unsigned char channel){
    unsigned char program_id,mode,id_od;
    unsigned char chan_cal[NUMBER_OF_CHANNELS];
    struct program lprogram;

    program_id = config.configuration.channel[channel-1].program_id;
    mode = config.configuration.channel[channel-1].mode;              //CURRENT,MIN,MAX etc

    lprogram = programs[program_id].program;                        //Get a local copy of the program structure

    chan_cal[0] = lprogram.id_od & CHAN1_UNCAL;
    chan_cal[1] = lprogram.id_od & CHAN2_UNCAL;                     //Need to unhardode this. maybe to a loop?

    id_od = (lprogram.id_od & ~(CHAN1_UNCAL|CHAN2_UNCAL));    //Mask CAL bits
    switch(program_element){
        case ID_OD:
            if(id_od == 0){
                display_message((unsigned char *)"TYPE++ID",WARNING,LINE1);
                break;
            }
            if(id_od == 1){
                display_message((unsigned char *)"TYPE++OD",WARNING,LINE1);
                break;
            }
            break;
        case BASE_VALUE:
            display_mixed("SV",&programs[program_id].program.base_value,FLOAT,0x00,WARNING,LINE1,7);
            break;
        case UPPER_MASTER:
            display_mixed("M1",&programs[program_id].program.upper_master,FLOAT,0x00,WARNING,LINE1,7);
            break;
        case LOWER_MASTER:
            display_mixed("M2",&programs[program_id].program.lower_master,FLOAT,0x00,WARNING,LINE1,7);
            break;
        case UPPER_LIMIT:
            display_mixed("USL",&programs[program_id].program.upper_limit,FLOAT,0x00,WARNING,LINE1,7);
            break;
        case LOWER_LIMIT:
            display_mixed("LSL",&programs[program_id].program.lower_limit,FLOAT,0x00,WARNING,LINE1,7);
            break;
        case ZERO:
            if(chan_cal[channel-1] == 0)
                display_mixed("ZRO+",&programs[program_id].program.zeroes[channel-1],UINT,0x00,WARNING,LINE1,4);
            else
                display_mixed("ZRO+",&programs[program_id].program.zeroes[channel-1],UINT,0x00,ERROR,LINE1,4);
            break;
        case SPAN:
            if(chan_cal[channel-1] == 0)
                display_mixed("SPN+",&programs[program_id].program.spans[channel-1],UINT,0x00,WARNING,LINE1,4);
            else
                display_mixed("SPN+",&programs[program_id].program.spans[channel-1],UINT,0x00,ERROR,LINE1,4);
            break;
        case PGM:
            display_mixed("PROG++",&config.configuration.channel[channel-1].program_id,UINT,0x00,WARNING,LINE1,2);
            break;
        case MODE:
            switch(mode){
                case INSTANT:
                    display_message((unsigned char *)"MODE+CUR",WARNING,LINE1);
                    break;
                case MIN:
                    display_message((unsigned char *)"MODE+MIN",WARNING,LINE1);
                    break;
                case DIFFERENCE:
                    display_message((unsigned char *)"MODE+DIF",WARNING,LINE1);
                    break;
                case TIR:
                    display_message((unsigned char *)"MODE+TIR",WARNING,LINE1);
                    break;
                default:
                    display_message((unsigned char *)"+ERROR+",ERROR,LINE1);
                    break;
            }
            break;

    }
}


void edit_program(void){
    unsigned int program_number;
    volatile unsigned char k;
//    unsigned char t;
    float tmp;
    unsigned char edit = WARNING;
    struct program lprogram;

    program_number = 0;
    display_clear(LINE_ALL);

    if(verify_passwd() < 0){
        return;
    }
//Select program to edit
    while(1){
        display_mixed("SET+++",&program_number,UINT,0x00,WARNING,LINE1,2);
        if(get_key_from_user(&k,TIMER_DELAY_10SEC) < 0){
            display_clear(LINE_ALL);
            return;
        }
        if(k == ESC){
            display_clear(LINE_ALL);
            return;
        }
        if(k == PRE){
            if(get_key_from_user(&k,TIMER_DELAY_20SEC) < 0){
                continue;
            }
            if(k != DOWN){
                continue;
            }
            if(program_number == 0){
                program_number = (NUMBER_OF_PROGRAMS-1);
                continue;
            }
            program_number--;
            continue;
        }
        if(k == DOWN){
            if(program_number == (NUMBER_OF_PROGRAMS-1)){
                program_number = 0;
                continue;
            }
            program_number++;
        }
        if(k == ENTER){
            break;
        }
    }

    display_mixed("SET+++",&program_number,UINT,0x03,ERROR,LINE1,2);    //Program for editing selected
edit_program:
    lprogram = programs[program_number].program;
    //Get ID_OD choice
    //t = lprogram.id_od;

        display_clear(LINE_ALL);
        display_message((unsigned char *)"SEL+IDOD",WARNING,LINE1);
        if((get_key_from_user(&k,TIMER_DELAY_20SEC) < 0)||(k == ESC)){
            return;
        }
        if(k == DOWN){
            goto edit_specific_value;
        }
        while(1){
            if((lprogram.id_od & 0x03) == ID){
                display_message((unsigned char *)"SEL+++ID",edit,LINE1);
            }
            else{
                display_message((unsigned char *)"SEL+++OD",edit,LINE1);
            }
            if(get_key_from_user(&k,TIMER_DELAY_20SEC) < 0){
                display_clear(LINE_ALL);
                return;
            }
            if((k != DOWN)&&(k != ENTER)){
                continue;
            }
            if(k == DOWN){
                lprogram.id_od ^= 0x01;         //Do not touch the calibration bits (upper two bits)
                edit = ERROR;
                continue;
            }
            if(k == ENTER){
                break;
            }
        }

//------------------------------------------------------------------------------
//Get specific value
edit_specific_value:
    tmp = lprogram.base_value;
    while(1){
        display_clear(LINE_ALL);
        display_message((unsigned char *)"SPECIFIC",WARNING,LINE1);
        if((get_key_from_user(&k,TIMER_DELAY_20SEC) < 0)||(k == ESC)){
            return;
        }
        if(k == DOWN){
            goto edit_upper_master;
        }
        if(get_float_from_user(lprogram.base_value,&tmp,TIMER_DELAY_20SEC,LINE1)<0){
            return;
        }
        if(tmp > MIN_DIA_CAPABILITY){
            lprogram.base_value = tmp;
        }
        break;
    }
//Get upper master
edit_upper_master:
    tmp = lprogram.upper_master;
    while(1){
        display_clear(LINE_ALL);
        display_message((unsigned char *)"++MASD1+",WARNING,LINE1);
        if((get_key_from_user(&k,TIMER_DELAY_20SEC) < 0)||(k == ESC)){
            return;
        }
        if(k == DOWN){
            goto edit_lower_master;
        }
        if(get_float_from_user(lprogram.base_value+0.020,&tmp,TIMER_DELAY_10SEC,LINE1)<0){
            return;
        }

        lprogram.upper_master = tmp;
        break;
    }
//Get Lower Master
edit_lower_master:
    tmp = lprogram.lower_master;
    while(1){
        display_clear(LINE_ALL);
        display_message((unsigned char *)"++MASD2+",WARNING,LINE1);
        if((get_key_from_user(&k,TIMER_DELAY_20SEC) < 0)||(k == ESC)){
            return;
        }
        if(k == DOWN){
            goto edit_upper_limit;
        }
        if(get_float_from_user(lprogram.base_value-0.020,&tmp,TIMER_DELAY_10SEC,LINE1)<0){
            return;
        }
        lprogram.lower_master = tmp;
        break;
    }
//Get upper limit
edit_upper_limit:
    tmp = lprogram.upper_limit;
    while(1){
        display_clear(LINE_ALL);
        display_message((unsigned char *)"USL+++++",WARNING,LINE1);
        if((get_key_from_user(&k,TIMER_DELAY_20SEC) < 0)||(k == ESC)){
            return;
        }
        if(k == DOWN){
            goto edit_lower_limit;
        }
        if(get_float_from_user(lprogram.base_value+0.010,&tmp,TIMER_DELAY_20SEC,1)<0){
            return;
        }
        lprogram.upper_limit = tmp;
        break;
    }
//Get lower limit
edit_lower_limit:
    tmp = lprogram.lower_limit;
    while(1){
        display_clear(LINE_ALL);
        display_message((unsigned char *)"LSL+++++",WARNING,LINE1);
        if((get_key_from_user(&k,TIMER_DELAY_20SEC) < 0)||(k == ESC)){
            return;
        }
        if(k == DOWN){
            goto program_edit_done;
        }
        if(get_float_from_user(lprogram.base_value-0.010,&tmp,TIMER_DELAY_20SEC,LINE1)<0){
            return;
        }
        lprogram.lower_limit = tmp;
        break;
    }
program_edit_done:
    display_clear(LINE_ALL);
    display_message((unsigned char *)"SAVE+PRG",ERROR,LINE1);

    if(get_key_from_user(&k,TIMER_DELAY_20SEC)<0){
        display_clear(LINE_ALL);
        return;
    }
    if(k == PRE){
        goto edit_program;
    }
    if(k != ENTER){
        display_clear(LINE_ALL);
        return;
    }
    programs[program_number].program = lprogram;
    save_program_data(program_number);
    display_message((unsigned char *)"PROG+SAV",MESSAGE,LINE1);
    _delay_ms(2000);
    display_clear(LINE_ALL);
}

void set_channel_mode(void){
    unsigned int channel = 1;
    volatile unsigned char k;
    unsigned char modes[][10] ={"MODE+CUR","MODE++MI","MODE++MA","MODE+DIF","MODE+TIR"};
    unsigned char edit;
    unsigned int current_mode;

    if(verify_passwd() < 0){
        display_clear(LINE_ALL);
        display_message((unsigned char *)"PWD++ERR",ERROR,LINE1);
        _delay_ms(2000);
        return;
    }

    while(1){
        display_mixed("CH++++",&channel,UINT,0x00,MESSAGE,LINE1,2);
        current_mode = (unsigned int)config.configuration.channel[channel-1].mode;
        if(get_key_from_user(&k,TIMER_DELAY_20SEC)<0){
            display_clear(LINE_ALL);
            return;
        }
        if(k == ENTER){
            break;
        }
        if(k == DOWN){
            channel++;
            if(channel > NUMBER_OF_CHANNELS){
                channel = 1;
            }
        }
    }


    while(1){
        display_message(modes[current_mode],WARNING,LINE1);
        if(get_key_from_user(&k,TIMER_DELAY_20SEC) < 0){
            display_clear(LINE_ALL);
            return;
        }
        switch(k){
            case ENTER:
                if(edit == 0){
                    display_message(modes[current_mode],WARNING,LINE1);
                    edit = 1;
                }
                else{
                    display_message(modes[current_mode],ERROR,LINE1);
                    if(get_key_from_user(&k,TIMER_DELAY_20SEC) < 0){
                        display_clear(LINE_ALL);
                        return;
                    }
                    if(k != ENTER){
                        display_clear(LINE_ALL);
                        return;
                    }
                    config.configuration.channel[channel-1].mode = (unsigned char)current_mode;
                    save_new_config();
                    display_message((unsigned char *)"CONF+SAV",MESSAGE,LINE1);
                    _delay_ms(1000);
                    display_clear(LINE_ALL);
                    return;
                }
                break;
            case DOWN:
                if(edit == 1){
                    current_mode++;
                    if(current_mode == NUMBER_OF_MODES){
                        current_mode = 0;
                    }
                    display_message(modes[current_mode],ERROR,LINE1);
                }
                break;
        }
    }
    //Select mode
    _delay_ms(2500);
    display_clear(LINE_ALL);
}