/***********************************************************************
* FILENAME:
*       him_serial.h
*
* DESCRIPTION:
*       Him Arduino Serial UART Routines.
*
* NOTES:
*       This library was written just for fun.
*
* AUTHOR:
*       Sven Himstedt
*
* LICENSE:
*       This library is based on HardwareSeial as part of the arduino core sourcecode.
*
*       Copyright (c) 2006 Nicholas Zambetti.  All right reserved.
*
*       This library is free software; you can redistribute it and/or
*       modify it under the terms of the GNU Lesser General Public
*       License as published by the Free Software Foundation; either
*       version 2.1 of the License, or (at your option) any later version.*       But give credit or you are an asshole.
*
* START DATE:
*       2017/11/18
*
* CHANGES:
*
***********************************************************************/

#ifndef _HIM_SERIAL_H_
#define _HIM_SERIAL_H_


#include "Arduino.h"

#include "him_serial_config.h"


// Define config for Serial.begin(baud, config);
#define HIM_SERIAL_CONFIG_5N1 0x00
#define HIM_SERIAL_CONFIG_6N1 0x02
#define HIM_SERIAL_CONFIG_7N1 0x04
#define HIM_SERIAL_CONFIG_8N1 0x06
#define HIM_SERIAL_CONFIG_5N2 0x08
#define HIM_SERIAL_CONFIG_6N2 0x0A
#define HIM_SERIAL_CONFIG_7N2 0x0C
#define HIM_SERIAL_CONFIG_8N2 0x0E
#define HIM_SERIAL_CONFIG_5E1 0x20
#define HIM_SERIAL_CONFIG_6E1 0x22
#define HIM_SERIAL_CONFIG_7E1 0x24
#define HIM_SERIAL_CONFIG_8E1 0x26
#define HIM_SERIAL_CONFIG_5E2 0x28
#define HIM_SERIAL_CONFIG_6E2 0x2A
#define HIM_SERIAL_CONFIG_7E2 0x2C
#define HIM_SERIAL_CONFIG_8E2 0x2E
#define HIM_SERIAL_CONFIG_5O1 0x30
#define HIM_SERIAL_CONFIG_6O1 0x32
#define HIM_SERIAL_CONFIG_7O1 0x34
#define HIM_SERIAL_CONFIG_8O1 0x36
#define HIM_SERIAL_CONFIG_5O2 0x38
#define HIM_SERIAL_CONFIG_6O2 0x3A
#define HIM_SERIAL_CONFIG_7O2 0x3C
#define HIM_SERIAL_CONFIG_8O2 0x3E



typedef void (*isr_func_t)(void*);

typedef void (*irq_rx_func_t)(char, void*);
typedef char (*irq_tx_func_t)(void*);


struct him_serial_reg_s {
    uint8_t ucsra;     // Offset: 0xC0, Reset: 0x20 - USART Control and Status Register 0 A
    uint8_t ucsrb;     // Offset: 0xC1, Reset: 0x00 - USART Control and Status Register 0 B
    uint8_t ucsrc;     // Offset: 0xC2, Reset: 0x06 - USART Control and Status Register 0 C
    uint8_t reserved;  // Offset: 0xC3, Reset: 0x00 - reserved
    uint16_t ubrr;     // Offset: 0xC4, Reset: 0x0000 - USART Baud Rate 0 Register Low and High Register
    uint8_t udr;       // Offset: 0xC6, Reset: 0x00 - USART I/O Data Register 0
};


struct him_serial_ringbuffer{
    char * buffer;
    uint8_t size;
    uint8_t wr_idx;
    uint8_t rd_idx;
};



class HimSerial
{
public:
    HimSerial();
    ~HimSerial();


    int init(uint32_t baud = 9600, uint8_t config = HIM_SERIAL_CONFIG_8N1);

    // RX interface functions
    int rx_begin(isr_func_t func, void * data);
    void rx_end();

    // default RX interface functions
    int rx_begin();
    int available(void);
    int peek(void);
    int read(void);

    // TX interface functions
    int tx_begin(isr_func_t func, void * data);
    void tx_end();

    // default TX interface functions
    int tx_begin();
    int availableforwrite();
    int flush();
    int write(char);

    // general interrupt functions
    void _isr_rx_complete();
    void _isr_data_empty();

public:

    // default interrupt functions
    static void isr_default_rx_complete(void*);
    static void isr_default_data_empty(void*);

private:

    volatile struct him_serial_reg_s * regs;

    struct {
        isr_func_t rx_complete_func;
        void * rx_complete_data;
        isr_func_t data_empty_func;
        void * data_empty_data;
    } isr;

    struct {
        bool serial;
        bool tx;
        bool rx;
        uint32_t baud;
        uint8_t config;
    } initialized;

#if HIM_SERIAL_TX_ENABLE
    char tx_ringbuffer_buffer[HIM_SERIAL_TX_BUFFER_SIZE];
    struct him_serial_ringbuffer tx_ringbuffer;
#endif

#if HIM_SERIAL_RX_ENABLE
    char rx_ringbuffer_buffer[HIM_SERIAL_RX_BUFFER_SIZE];
    struct him_serial_ringbuffer rx_ringbuffer;
    uint16_t rx_overflow_counter;
#endif

};



extern HimSerial HimSer;



#define him_serial_init(baudrate)               HimSer.init(baudrate);
#define him_serial_init_ex(baudrate,config)     HimSer.init(baudrate,config);

#define him_serial_availableforwrite()          HimSer.availableforwrite()
#define him_serial_flush()                      HimSer.flush()
#define him_serial_write(value)                 HimSer.write(value)

#define him_serial_rx_begin()                   HimSer.rx_begin()
#define him_serial_rx_end()                     HimSer.rx_end()
#define him_serial_available()                  HimSer.available()
#define him_serial_read()                       HimSer.read()
#define him_serial_peek()                       HimSer.peek()

#define him_serial_rx_begin_custom(func,data)   HimSer.rx_begin(func,data)



#endif /* _HIM_SERIAL_H_ */