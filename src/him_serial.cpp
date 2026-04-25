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

static int ringbuffer_put(struct him_serial_ringbuffer * ringbuffer, uint8_t value) {
    int ret = -1;

    if (ringbuffer_free(ringbuffer) > 0) {
        ringbuffer->buffer[ringbuffer->wr_idx] = value;
        ringbuffer->wr_idx = (ringbuffer->wr_idx + 1) % ringbuffer->size;
        ret = 1;
    }

    return ret;
}

static int ringbuffer_put_safe(struct him_serial_ringbuffer * ringbuffer, uint8_t value) {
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
#define HIM_SERIAL_REGS 0xc0



//
// The HimSerial class C'tor and D'tor
//

HimSerial::HimSerial()
{
    regs = (struct him_serial_reg_s *)HIM_SERIAL_REGS;

    irq_callback.rx_func = NULL;
    irq_callback.rx_data = NULL;

    irq_callback.tx_func = NULL;
    irq_callback.tx_data = NULL;

    initialized.serial   = false;
    initialized.tx       = false;
    initialized.rx       = false;
    initialized.baudrate = 0;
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

void HimSerial::irq_rx_routine() {
    uint8_t value;

    value = regs->udr;

    if (irq_callback.rx_func) {
        irq_callback.rx_func(value, irq_callback.rx_data);
    }
}

void HimSerial::irq_tx_routine() {
    int value = -1;

    if (irq_callback.tx_func) {
        value = irq_callback.tx_func(irq_callback.tx_data);
    }

    if (value > 0) {
        regs->udr = (uint8_t)value;
    }
}

// assign the interrupt functions
#if HIM_SERIAL_ENABLE
    #if defined(USART_RX_vect)
        ISR(USART_RX_vect)   { HimSer.irq_rx_routine(); }
    #elif defined(USART_RXC_vect)
        ISR(USART_RXC_vect)   { HimSer.irq_rx_routine(); }
    #endif
    ISR(USART_UDRE_vect) { HimSer.irq_tx_routine(); }
#endif



//
// HimSerial setup and start functions
//

int HimSerial::init(uint32_t baudrate, uint8_t config)
{
    int res = -1;

    if (!initialized.serial) {

        // FIXME - have a look at HardwareSerial.cpp
        // hardcoded exception for 57600 for compatibility with the bootloader
        // shipped with the Duemilanove and previous boards and the firmware
        // on the 8U2 on the Uno and Mega 2560. Also, The baud_setting cannot
        // be > 4095, so switch back to non-u2x mode if the baud rate is too
        // low.

        regs->ucsra = 1 << U2X0;
        regs->ubrr = (F_CPU / 4 / baudrate - 1) / 2;
        regs->ucsrc = config;

        initialized.baudrate = baudrate;
        initialized.config = config;
        initialized.serial = true;
        initialized.tx = false;
        initialized.rx = false;

        res = 0;
    } else if (initialized.baudrate == baudrate && initialized.config == config) {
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

int HimSerial::tx_begin(irq_tx_func_t func, void * data)
{
    if (!initialized.serial) {
        return -1;
    }

    irq_callback.tx_func = func;
    irq_callback.tx_data = data;

    regs->ucsrb |= (1 << TXEN0);

    initialized.tx = true;

    return 0;
}

void HimSerial::tx_end()
{
    regs->ucsrb &= ~((1 << TXEN0) | (1 << UDRIE0));

    irq_callback.tx_func = 0;
    irq_callback.tx_data = 0;

    initialized.tx = false;
}

void HimSerial::tx_irq_enable()
{
    regs->ucsrb |= (1 << UDRIE0);
}

void HimSerial::tx_irq_disable()
{
    regs->ucsrb &= ~(1 << UDRIE0);
}

bool HimSerial::tx_irq_is_enabled()
{
    return !!(regs->ucsrb & (1 << UDRIE0));
}



int HimSerial::rx_begin(irq_rx_func_t func, void * data)
{
    if (!initialized.serial) {
        return -1;
    }
    
    irq_callback.rx_func = func;
    irq_callback.rx_data = data;

    regs->ucsrb |= ((1 << RXEN0) | (1 << RXCIE0) );

    initialized.rx = true;

    return 0;
}

void HimSerial::rx_end()
{
    regs->ucsrb &= ~((1 << RXEN0) | (1 << RXCIE0));

    irq_callback.rx_func = 0;
    irq_callback.rx_data = 0;

    initialized.rx = false;
}



//
// default tx functions
//

#if HIM_SERIAL_TX_ENABLE

int HimSerial::tx_begin()
{
    int res = -1;

    res = tx_begin(irq_callback_tx_default, (void*)this);
    
    tx_ringbuffer.wr_idx = 0;
    tx_ringbuffer.rd_idx = 0;

    return res;
}

int HimSerial::write(char value)
{
    int ret = -1;

    if (!initialized.tx) {
        return -1;
    }

    if (ringbuffer_free(&tx_ringbuffer) <= 0) {
        unsigned long timeout = millis() + 50;
        while ((ringbuffer_free(&tx_ringbuffer) <= 0) && (millis() < timeout));
    }

    ret = ringbuffer_put_safe(&tx_ringbuffer, value);

    // call interrupt functions manually to trigger the transfer when idle
    if ((ret > 0) && !tx_irq_is_enabled()) {
        tx_irq_enable();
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

int HimSerial::irq_callback_tx_default(void* data)
{
    HimSerial * self = (HimSerial *)data;

    int value = ringbuffer_get(&self->tx_ringbuffer);

    if (value < 0) {
        self->tx_irq_disable();
    }

    return value;
}

#else

int HimSerial::tx_begin()   {return -1}
int HimSerial::write()      {return -1}
int HimSerial::availableforwrite() {return 0}
int HimSerial::flush()      {return -1}
int HimSerial::irq_callback_tx_default(void* data) {}

#endif



//
// default rx functions
//

#if HIM_SERIAL_RX_ENABLE

int HimSerial::rx_begin()
{
    int res = -1;

    res = rx_begin(irq_callback_rx_default, (void*)this);
    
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

void HimSerial::irq_callback_rx_default(uint8_t value, void* data)
{
    HimSerial * self = (HimSerial *)data;

    int res = ringbuffer_put(&self->rx_ringbuffer, value);

    self->rx_overflow_counter += (res<0) ? 1 : 0; 
}

#else

int HimSerial::rx_begin()  {return -1}
int HimSerial::available() {return 0}
int HimSerial::peek()      {return -1}
int HimSerial::read()      {return -1}
void HimSerial::irq_callback_rx_default(char value, void* data) {}

#endif



//
// global HimSerial object
//

HimSerial HimSer = HimSerial();
