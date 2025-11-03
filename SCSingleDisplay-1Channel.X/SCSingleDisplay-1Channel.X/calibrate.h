/*
 * File:   calibrate.h
 * Author: archis
 *
 * Created on 10 September, 2022, 7:39 PM
 */

#ifndef CALIBRATE_H
#define	CALIBRATE_H

#ifdef	__cplusplus
extern "C" {
#endif

void calibrate_masters(unsigned char channel);
unsigned int get_master_reading(unsigned char channel);

    extern union program_union programs[NUMBER_OF_PROGRAMS];
    extern union config_union config;

    extern unsigned char mode;
    extern unsigned char program_number;

#ifdef	__cplusplus
}
#endif

#endif	/* CALIBRATE_H */

