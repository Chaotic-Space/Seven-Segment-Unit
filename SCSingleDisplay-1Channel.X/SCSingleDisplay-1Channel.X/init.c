//#include <xc.h>
#include <avr/io.h>
#include "init.h"
#include "misc.h"

//#include "vars.h"

void init_timerA(void){
    TCA0.SINGLE.PER = 1875;   //Approximately 1mSec at 24MHz OSC.
    TCA0.SINGLE.CTRLA = (TCA_SINGLE_CLKSEL2_bm | TCA_SINGLE_CLKSEL0_bm);    //Divide by 8.
//    TCA0.SINGLE.CTRLECLR |= TCA_SINGLE_DIR_bm;      //Count Down
    TCA0.SINGLE.INTCTRL = TCA_SINGLE_OVF_bm;
    TCA0.SINGLE.CTRLA |= TCA_SINGLE_ENABLE_bm;
}

void init_ports(void){
    PORTD.DIRSET |= (PIN1_bm|PIN0_bm);    //LED D2
    PORTMUX.USARTROUTEA = 0x05; //USART0 and USART1 to ALT1 position

    PORTE.DIR |= COL_MASK;            //PE2,3 output. PE4,5,6,7 Input
    PORTE.OUTCLR = COL_MASK;           //Columns low
    PORTE.PIN7CTRL = PORT_PULLUPEN_bm;  //Enable pullup on row pins
    PORTE.PIN6CTRL = PORT_PULLUPEN_bm;
    PORTE.PIN5CTRL = PORT_PULLUPEN_bm;
    PORTE.PIN4CTRL = PORT_PULLUPEN_bm;
//    PORTE.PINCTRLSET = 0x08;    //Pullup enable for Rows and columns on PORTE
//    PORTE.PINCTRLUPD = 0xFC;    //Update row and column pin config
}

void init_vars(void){
    key_press = 0;
    kbd_state = WAITING_FOR_PRESS;
    data_acquired = 0;
    acquire_data = 100;
}

//Use PD3/AIN3 ( On Pin5 of J13) : First sensor.
//Use PD4/AIN4 ( On Pin5 of J14) : Second sensor
void init_adc(void){
    PORTD.PIN3CTRL = 0x04;  //Disable input buffer
    VREF.ADC0REF |= 0x82;   //Reference always on. 4.096V reference selected
    ADC0.CTRLA = 0x80;      //Run in Standby. Right justify, 12-bit, No free run,disabled
    ADC0.CTRLB = 0x04;      //Accumulate 16 samples automatically
    ADC0.CTRLC = 0x04;      //Divide CLK_PER by 16
    ADC0.CTRLD = 0x03;      //64 cycle startup delay
    ADC0.SAMPCTRL = 32;     //32 ADC cycles for sample settling
    ADC0.MUXPOS = 20;     //AIN20. Will be changed in read_sensor
    ADC0.MUXNEG = 0x40;     //Single ended mode with MUXNEG connected to ground
    ADC0.SAMPCTRL = 0x10;   //Increase sampling time by 16 Clocks
//    ADC0.INTCTRL = 0x01;    //Enable RESULT READY INTERRUPT
//    ADC0.EVCTRL = 0x01;     //Enable event reception

//    EVSYS.CHANNEL0 = 0x80;  //TCA0 overflow event selected on Channel 0
//    EVSYS.USERADC0START = EVSYS_USER_CHANNEL0_gc;

    ADC0.CTRLA |= 0x01;     //Enable ADC
}

//UART4
//PE0 is TXD
//PE1 is RXD
//PC3 is direction control
void init_uart_485(void){
    PORTE.DIRSET |= PIN0_bm;        //TxD set as output
    PORTE.DIRCLR |= PIN1_bm;        //RxD set as input
    USART4.BAUD = (uint16_t)(USART4_BAUD_RATE(19200));
    USART4.CTRLC = (USART_CHSIZE0_bm|USART_CHSIZE1_bm);
    USART4.CTRLB = (USART_TXEN_bm|USART_RXEN_bm);

}

//UART2
//PF0 is TX
//PF1 is RX
//UART1
//PC4 is TX
//PC5 is RX
void init_uart_232(void){
    PORTC.DIRSET = PIN4_bm;        //TxD set as output
    PORTC.DIRCLR = PIN5_bm;        //RxD set as input
    PORTMUX.USARTROUTEA |= PORTMUX_USART10_bm;    //Route USAR1 to ALT1
    USART1.BAUD = (uint16_t)(USART1_BAUD_RATE(19200));
    USART1.CTRLB = (USART_TXEN_bm|USART_RXEN_bm);

    PORTF.DIRSET = PIN0_bm;        //TxD set as output
    PORTF.DIRCLR = PIN1_bm;        //RxD set as input
    USART2.BAUD = (uint16_t)(USART2_BAUD_RATE(19200));
    USART2.CTRLB = (USART_TXEN_bm|USART_RXEN_bm);
}

//UART0 : Need only TX
//PA4 is TX
void init_uart_7seg(void){
    PORTA.DIRSET = PIN4_bm;        //TxD set as output
    USART0.BAUD = (uint16_t)(USART0_BAUD_RATE(57600));//(uint16_t)(USART0_BAUD_RATE(57600));
    USART0.CTRLC = (USART_CHSIZE0_bm|USART_CHSIZE1_bm);
    USART0.CTRLB = (USART_TXEN_bm);
}

//UART3
//PB0 is TX
//PB1 is RX
void init_uart_usb(void){
    PORTB.DIRSET = PIN0_bm;        //TxD set as output
    PORTB.DIRCLR = PIN1_bm;        //RxD set as input
    USART3.BAUD = (uint16_t)(USART3_BAUD_RATE(19200));
    USART3.CTRLC = (USART_CHSIZE0_bm|USART_CHSIZE1_bm);
    USART3.CTRLB = (USART_TXEN_bm|USART_RXEN_bm);
}

