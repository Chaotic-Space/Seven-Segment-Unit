/*
 * File:   defines.h
 * Author: archis
 *
 * Created on 24 May, 2022, 12:50 PM
 */

#ifndef DEFINES_H
#define	DEFINES_H


#define ENTER 0x1D
#define ESC   0x2D
#define DOWN  0x35
#define RIGHT 0x39
#define MST2  0x1E
#define MST1  0x2E
#define SET   0x36
#define PRE   0x3A

#define CHAN1_UNCAL 0x80
#define CHAN2_UNCAL 0x40
#define PROGRAM_DATA_ADDRESS 0x00           //Program1 starts at loation 0x00
#define MIN_SPAN_FOR_1MICRON 400   //Difference between zero and span required to get 1micron resolution with 12 bit ADC
#define SCALE_FOR_1MICRON 4         //4 counts per micron is minimum required scaaling
#define NUMBER_OF_MODES 5
//#define EEPROM_END 512
#define MIN_DIA_CAPABILITY 6.0

#define DEFAULT_SPAN 3000
#define DEFAULT_ZERO 2400
#define SPAN_CHECK

#define LONG_PRESS_TIME TIMER_DELAY_3SEC

//#define DEBUG_VAL_PRINTING

#define NUMBER_OF_PROGRAMS 16
#define NUMBER_OF_CHANNELS 1
#define PASSWORD_LENGTH 8

#define COL_MASK (PIN3_bm|PIN2_bm)
#define ROW_MASK (PIN7_bm|PIN6_bm|PIN5_bm|PIN4_bm)

enum {WAITING_FOR_PRESS,PRESS_DEBOUNCE,WAITING_FOR_RELEASE,RELEASE_DEBOUNCE};
enum {ACCEPT_READING,REJECT_READING,REWORK_READING,ERROR,WARNING,MESSAGE};
enum {ID,OD};
enum {CHANNEL1,CHANNEL2};
enum {ACCEPT,REJECT,REWORK};
enum {INSTANT,MIN,MAX,DIFFERENCE,TIR};
enum {UINT,INT,FLOAT,CHAR};
enum {NO_LOCK,LOCK_START,LOCK_END,LOCK_ABORT};

//Each member of the array decides which program is running for that channel

struct channel {
    unsigned char program_id;
    unsigned char mode;         //Current,Min,Max,Difference (Min-Max), TIR
};  //Size = 2 bytes

#define SIZE_CHANNEL ((sizeof(char)*1)+(sizeof(char)*1))

struct program {
    unsigned char id_od;        //Measure mode parameters on id or od. Upper two bits indicates if program cal for Chan1/2
    float base_value;           //Also called specific value
    float upper_master;
    float lower_master;
    float upper_limit;
    float lower_limit;
    unsigned int zeroes[NUMBER_OF_CHANNELS];
    unsigned int spans[NUMBER_OF_CHANNELS];
    unsigned int crc16;
};  //Size = 31 bytes
//For 16 programs 496 bytes expended

#define SIZE_PROGRAM (sizeof(char)+(sizeof(float)*5+(sizeof(int)*NUMBER_OF_CHANNELS*2)+sizeof(int)))

struct configuration {
    struct channel channel[NUMBER_OF_CHANNELS]; //Each element decides which program is assigned to it.
    unsigned char passwd[PASSWORD_LENGTH];   //Key sequence based password. Not numerical
    unsigned int crc16;
}; //Size = 14 bytes
//For one configuration 14 bytes expended. Total EEPROM expended = 496 + 14 = 510 bytes

#define SIZE_CONFIGURATION (sizeof(char)*8)+sizeof(int)+(NUMBER_OF_CHANNELS*SIZE_CHANNEL)
//#define CONFIGURATION_DATA_ADDRESS (500U-SIZE_CONFIGURATION)
#define CONFIGURATION_DATA_ADDRESS (PROGRAM_DATA_ADDRESS + 496)

union config_union {
    struct configuration configuration;
    unsigned char configuration_bytes[SIZE_CONFIGURATION];
};


union program_union {
    struct program program;
    unsigned char program_bytes[SIZE_PROGRAM];
};

#define TIMER_DELAY_1SEC 200U
#define TIMER_DELAY_2SEC 400U
#define TIMER_DELAY_3SEC 600U
#define TIMER_DELAY_4SEC 800U
#define TIMER_DELAY_5SEC 1000U
#define TIMER_DELAY_6SEC 1200U
#define TIMER_DELAY_7SEC 1400U
#define TIMER_DELAY_8SEC 1600U
#define TIMER_DELAY_9SEC 1900U
#define TIMER_DELAY_10SEC 2000U
#define TIMER_DELAY_20SEC 4000U
#define TIMER_DELAY_30SEC 6000U
//#define F_CPU 4000000UL
#ifndef F_CPU
    #define F_CPU 24000000UL
#endif

//#define F_CPU 40000000UL

    union split_int {
        unsigned int tosplit;
        unsigned char split[2];
    };

#define VERSION "SD100123"      //Single Display Week 10, Day 1 of 2023. Week start Sunday
#ifdef	__cplusplus
extern "C" {
#endif

#ifdef	__cplusplus
}
#endif

#endif	/* DEFINES_H */

