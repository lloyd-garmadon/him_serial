/***********************************************************************
* FILENAME:
*       him_serial.cpp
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
#include "Arduino.h"

#include "him_serial.h"

//
// some static ringbuffer helper functions
//

static uint8_t ringbuffer_filled(struct him_serial_ringbuffer * ringbuffer) {
    if (ringbuffer->wr_idx < ringbuffer->rd_idx) {
        return ringbuffer->size + ringbuffer->wr_idx - ringbuffer->rd_idx;
    } else {
        return ringbuffer->wr_idx - ringbuffer->rd_idx;
    }
}

static uint8_t ringbuffer_free(struct him_serial_ringbuffer * ringbuffer) {
    if (ringbuffer->wr_idx < ringbuffer->rd_idx) {
        return ringbuffer->rd_idx - ringbuffer->wr_idx - 1;
    } else {
        return ringbuffer->size + ringbuffer->rd_idx - ringbuffer->wr_idx - 1;
    }
}

static int ringbuffer_peek(struct him_serial_ringbuffer * ringbuffer) {
    if (ringbuffer_filled(ringbuffer) > 0) {
        return ((uint8_t *)ringbuffer->buffer)[ringbuffer->rd_idx];
    } else {
        return -1;
    }
}

static int ringbuffer_get(struct him_serial_ringbuffer * ringbuffer) {
    int ret = -1;

    if (ringbuffer_filled(ringbuffer) > 0) {
        ret = ((uint8_t *)ringbuffer->buffer)[ringbuffer->rd_idx];
        ringbuffer->rd_idx = (ringbuffer->rd_idx + 1) % ringbuffer->size;
    }

    return ret;
}

static int ringbuffer_get_safe(struct him_serial_ringbuffer * ringbuffer) {
    int ret = -1;

    if (ringbuffer_filled(ringbuffer) > 0) {
        cli();
            ret = ((uint8_t *)ringbuffer->buffer)[ringbuffer->rd_idx];
            ringbuffer->rd_idx = (ringbuffer->rd_idx + 1) % ringbuffer->size;
        sei();
    }

    return ret;
}

static int ringbuffer_put(struct him_serial_ringbuffer * ringbuffer, char value) {
    int ret = -1;

    if (ringbuffer_free(ringbuffer) > 0) {
        ringbuffer->buffer[ringbuffer->wr_idx] = value;
        ringbuffer->wr_idx = (ringbuffer->wr_idx + 1) % ringbuffer->size;
        ret = 1;
    }

    return ret;
}

static int ringbuffer_put_safe(struct him_serial_ringbuffer * ringbuffer, char value) {
    int ret = -1;

    if (ringbuffer_free(ringbuffer) > 0) {
        cli();
            ringbuffer->buffer[ringbuffer->wr_idx] = value;
            ringbuffer->wr_idx = (ringbuffer->wr_idx + 1) % ringbuffer->size;
        sei();
        ret = 1;
    }

    return ret;
}



//
// hardware register address
//

#if defined(UCSRA) 
    #define HIM_SERIAL_REGS         UCSRA
#elif defined(UCSR0A)
    //#define HIM_SERIAL_REGS UCSR0A
    #define HIM_SERIAL_REGS 0xc0
#endif



//
// The HimSerial class C'tor and D'tor
//

HimSerial::HimSerial()
{
    regs = (struct him_serial_reg_s *)HIM_SERIAL_REGS;

    isr.rx_complete_func = NULL;
    isr.rx_complete_data = NULL;

    isr.data_empty_func  = NULL;
    isr.data_empty_data  = NULL;

    initialized.serial   = false;
    initialized.tx       = false;
    initialized.rx       = false;
    initialized.baud     = 0;
    initialized.config   = 0;

#if HIM_SERIAL_TX_ENABLE
    tx_ringbuffer.buffer = tx_ringbuffer_buffer;
    tx_ringbuffer.size   = HIM_SERIAL_TX_BUFFER_SIZE;
    tx_ringbuffer.wr_idx = 0;
    tx_ringbuffer.rd_idx = 0;
#endif

#if HIM_SERIAL_RX_ENABLE
    rx_ringbuffer.buffer = rx_ringbuffer_buffer;
    rx_ringbuffer.size   = HIM_SERIAL_RX_BUFFER_SIZE;
    rx_ringbuffer.wr_idx = 0;
    rx_ringbuffer.rd_idx = 0;
#endif

}


HimSerial::~HimSerial()
{
}



//
// general interrupt functions
//

void HimSerial::_isr_rx_complete() {
    if (isr.rx_complete_func) isr.rx_complete_func(isr.rx_complete_data);
    //regs->ucsra |= (1<<RXC0);
}

void HimSerial::_isr_data_empty() {
    if (isr.data_empty_func)  isr.data_empty_func(isr.data_empty_data);
    //regs->ucsra |= (1<<UDRE0);
}

// assign the interrupt functions
#if HIM_SERIAL_ENABLE
    #if defined(USART_RX_vect)
        ISR(USART_RX_vect)   { HimSer._isr_rx_complete(); }
    #elif defined(USART_RXC_vect)
        ISR(USART_RXC_vect)   { HimSer._isr_rx_complete(); }
    #endif
    ISR(USART_UDRE_vect) { HimSer._isr_data_empty(); }
#endif



//
// HimSerial setup and start functions
//

int HimSerial::init(uint32_t baud, uint8_t config)
{
    int res = -1;

    if (!initialized.serial) {
        initialized.baud = baud;
        initialized.config = config;

        uint16_t baud_setting;
        if (((F_CPU == 16000000UL) && (baud == 57600)) || (baud_setting >4095)) {
            // hardcoded exception for 57600 for compatibility with the bootloader
            // shipped with the Duemilanove and previous boards and the firmware
            // on the 8U2 on the Uno and Mega 2560. Also, The baud_setting cannot
            // be > 4095, so switch back to non-u2x mode if the baud rate is too
            // low.
            baud_setting = (F_CPU / 8 / baud - 1) / 2;
            regs->ucsra = 0;
        } else {
            baud_setting = (F_CPU / 4 / baud - 1) / 2;
            regs->ucsra = 1 << U2X0;
        }

        // assign the baud_setting, a.k.a. ubrr (USART Baud Rate Register)
        regs->ubrr = baud_setting;

#if defined(__AVR_ATmega8__)
        // select UCSRC register (shared with UBRRH)
        config |= 0x80; 
#endif
        regs->ucsrc = config;

        initialized.serial = true;
        initialized.tx = false;
        initialized.rx = false;

        res = 0;
    } else if (initialized.baud == baud && initialized.config == config) {
        initialized.tx = false;
        initialized.rx = false;
        res = 0;
    }

#if HIM_SERIAL_RX_ENABLE
    if (!res) {
        res = this->rx_begin();
    }
#endif

#if HIM_SERIAL_TX_ENABLE
    if (!res) {
        res = this->tx_begin();
    }
#endif

    return res;
}

int HimSerial::tx_begin(isr_func_t func, void * data)
{
    if (!initialized.serial) {
        return -1;
    }

    isr.data_empty_func = func;
    isr.data_empty_data = data;

    regs->ucsrb |= ((1 << TXEN0) | (1 << UDRIE0));

    initialized.tx = true;

    return 0;
}

void HimSerial::tx_end()
{
    regs->ucsrb &= ~((1 << TXEN0) | (1 << UDRIE0));

    isr.data_empty_func = 0;
    isr.data_empty_data = 0;

    initialized.tx = false;
}

int HimSerial::rx_begin(isr_func_t func, void * data)
{
    if (!initialized.serial) {
        return -1;
    }
    
    isr.rx_complete_func = func;
    isr.rx_complete_data = data;

    regs->ucsrb |= ((1 << RXEN0) | (1 << RXCIE0) );

    initialized.rx = true;

    return 0;
}

void HimSerial::rx_end()
{
    regs->ucsrb &= ~((1 << RXEN0) | (1 << RXCIE0));

    isr.rx_complete_func = 0;
    isr.rx_complete_data = 0;

    initialized.rx = false;
}



//
// default tx functions
//

#if HIM_SERIAL_TX_ENABLE

int HimSerial::tx_begin()
{
    int res = -1;

    res = tx_begin(isr_default_data_empty, (void*)this);
    
    tx_ringbuffer.wr_idx = 0;
    tx_ringbuffer.rd_idx = 0;

    return res;
}

int HimSerial::write(char value)
{
    int ret = -1;

    if (!initialized.tx) {
        ret = -1;
    } else {
        unsigned long timeout = millis() + 50;
        while (((ret = ringbuffer_free(&tx_ringbuffer)) <= 0) && (millis() < timeout));
        if (ret > 0) {
            ret = ringbuffer_put_safe(&tx_ringbuffer, value);
        }
    }

    // call interrupt functions manually to trigger the transfer when idle
    if (ret > 0) {
        if (regs->ucsra & (1 << UDRE0)) {
            regs->ucsra |= 1 << UDRE0;
        }
    }

    return ret;
}

int HimSerial::availableforwrite(){
    return ringbuffer_free(&tx_ringbuffer);
}

int HimSerial::flush(){
    cli();
        tx_ringbuffer.rd_idx = tx_ringbuffer.wr_idx = 0;
    sei();

    return 0;
}

void HimSerial::isr_default_data_empty(void* data)
{
    HimSerial * self = (HimSerial *)data;

    //if (self->regs->ucsra & (1 << UDRE0)) {
        int value = ringbuffer_get(&self->tx_ringbuffer);
        if (value >= 0) {
            self->regs->udr = (uint8_t)value;
        }
    //}
}

#else

int HimSerial::tx_begin()   {return -1}
int HimSerial::write()      {return -1}
int HimSerial::availableforwrite() {return 0}
int HimSerial::flush()      {return -1}
void HimSerial::isr_default_data_empty(void* data) {}

#endif



//
// default rx functions
//

#if HIM_SERIAL_RX_ENABLE

int HimSerial::rx_begin()
{
    int res = -1;

    res = rx_begin(isr_default_rx_complete, (void*)this);
    
    rx_ringbuffer.wr_idx = 0;
    rx_ringbuffer.rd_idx = 0;

    rx_overflow_counter = 0;

    return res;
}

int HimSerial::available()
{
    return ringbuffer_filled(&rx_ringbuffer);
}

int HimSerial::peek()
{
    return ringbuffer_peek(&rx_ringbuffer);
}

int HimSerial::read()
{
    return ringbuffer_get_safe(&rx_ringbuffer);
}

void HimSerial::isr_default_rx_complete(void* data)
{
    HimSerial * self = (HimSerial *)data;

    // Just write it to the input buffer
    int res = ringbuffer_put(&self->rx_ringbuffer, self->regs->udr);

    self->rx_overflow_counter += (res<0) ? 1 : 0; 
}

#else

int HimSerial::rx_begin()  {return -1}
int HimSerial::available() {return 0}
int HimSerial::peek()      {return -1}
int HimSerial::read()      {return -1}
void HimSerial::isr_default_rx_complete(void* data) {}

#endif



//
// global HimSerial object
//

HimSerial HimSer = HimSerial();
