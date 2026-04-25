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
*       This library is free software.
*       You can redistribute it and/or modify it.
*       But give credit or you are an asshole.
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



typedef void (*irq_rx_func_t)(uint8_t, void*);
typedef int (*irq_tx_func_t)(void*);



struct him_serial_reg_s {
    uint8_t ucsra;     // Offset: 0xC0, Reset: 0x20 - USART Control and Status Register 0 A
    uint8_t ucsrb;     // Offset: 0xC1, Reset: 0x00 - USART Control and Status Register 0 B
    uint8_t ucsrc;     // Offset: 0xC2, Reset: 0x06 - USART Control and Status Register 0 C
    uint8_t reserved;  // Offset: 0xC3, Reset: 0x00 - reserved
    uint16_t ubrr;     // Offset: 0xC4, Reset: 0x0000 - USART Baud Rate 0 Register Low and High Register
    uint8_t udr;       // Offset: 0xC6, Reset: 0x00 - USART I/O Data Register 0
};

struct him_serial_ringbuffer{
    uint8_t * buffer;
    uint8_t size;
    uint8_t wr_idx;
    uint8_t rd_idx;
};



class HimSerial
{
public:
    HimSerial();
    ~HimSerial();


    int init(uint32_t baudrate = 9600, uint8_t config = HIM_SERIAL_CONFIG_8N1);

    // RX interface functions
    int rx_begin(irq_rx_func_t func, void * data);
    void rx_end();

    // default RX interface functions
    int rx_begin();
    int available(void);
    int peek(void);
    int read(void);

    void tx_irq_enable();
    void tx_irq_disable();
    bool tx_irq_is_enabled();

    // TX interface functions
    int tx_begin(irq_tx_func_t func, void * data);
    void tx_end();

    // default TX interface functions
    int tx_begin();
    int availableforwrite();
    int flush();
    int write(char);


public:

    // general interrupt functions
    void irq_rx_routine();
    void irq_tx_routine();

    // default interrupt functions
    static void irq_callback_rx_default(uint8_t value, void* data);
    static int irq_callback_tx_default(void*);

private:

    volatile struct him_serial_reg_s * regs;

    struct {
        irq_rx_func_t rx_func;
        void * rx_data;

        irq_tx_func_t tx_func;
        void * tx_data;
    } irq_callback;

    struct {
        bool serial;
        bool tx;
        bool rx;
        uint32_t baudrate;
        uint8_t config;
    } initialized;

#if HIM_SERIAL_TX_ENABLE
    uint8_t tx_ringbuffer_buffer[HIM_SERIAL_TX_BUFFER_SIZE];
    struct him_serial_ringbuffer tx_ringbuffer;
#endif

#if HIM_SERIAL_RX_ENABLE
    uint8_t rx_ringbuffer_buffer[HIM_SERIAL_RX_BUFFER_SIZE];
    struct him_serial_ringbuffer rx_ringbuffer;
    uint16_t rx_overflow_counter;
#endif

};



extern HimSerial HimSer;



#define him_serial_init(baudrate)               HimSer.init(baudrate);
#define him_serial_init_ex(baudrate,config)     HimSer.init(baudrate,config);

#define him_serial_tx_begin()                   HimSer.tx_begin()
#define him_serial_tx_end()                     HimSer.tx_end()
#define him_serial_tx_irq_enable()              HimSer.tx_irq_enable()
#define him_serial_tx_irq_disable()             HimSer.tx_irq_disable()
#define him_serial_tx_irq_is_enabled()          HimSer.tx_irq_is_enabled()
#define him_serial_availableforwrite()          HimSer.availableforwrite()
#define him_serial_flush()                      HimSer.flush()
#define him_serial_write(value)                 HimSer.write(value)

#define him_serial_rx_begin()                   HimSer.rx_begin()
#define him_serial_rx_end()                     HimSer.rx_end()
#define him_serial_available()                  HimSer.available()
#define him_serial_read()                       HimSer.read()
#define him_serial_peek()                       HimSer.peek()

#define him_serial_tx_begin_custom(func,data)   HimSer.tx_begin(func,data)
#define him_serial_rx_begin_custom(func,data)   HimSer.rx_begin(func,data)



#endif /* _HIM_SERIAL_H_ */