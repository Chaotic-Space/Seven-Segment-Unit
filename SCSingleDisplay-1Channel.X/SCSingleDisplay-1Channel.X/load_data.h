/*
 * File:   load_data.h
 * Author: archis
 *
 * Created on 19 May, 2022, 9:50 PM
 */

#ifndef LOAD_DATA_H
#define	LOAD_DATA_H

#ifdef	__cplusplus
extern "C" {
#endif

    void load_config(void);
    void load_default_config(void);
    void load_default_program(unsigned char which);
    void load_programs(void);
    void save_new_config(void);
    void view_program_data(void);
    void save_program_data(unsigned char which_program);
    void edit_program(void);
    void set_channel_mode(void);

extern union program_union programs[NUMBER_OF_PROGRAMS];
extern union config_union config;
extern unsigned char enter_state;

#ifdef	__cplusplus
}
#endif

#endif	/* LOAD_DATA_H */

