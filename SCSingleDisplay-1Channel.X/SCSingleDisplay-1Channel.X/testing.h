/*
 * File:   testing.h
 * Author: archis
 *
 * Created on 9 September, 2022, 7:41 PM
 */

#ifndef TESTING_H
#define	TESTING_H

#ifdef	__cplusplus
extern "C" {
#endif

    void kbd_test(void);
    void display_test(void);
    void adc_test(void);
    void serial_test(void);
    void test_terminal(void);       //Interface on serial port to do testing
    void test_term_kbd(void);       //Interface on keyboard to test peripherals



#ifdef	__cplusplus
}
#endif

#endif	/* TESTING_H */

