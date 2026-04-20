/***********************************************************************
* FILENAME:
*       him_serial_config.h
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

#ifndef _HIM_SERIAL_CONFIG_H_
#define _HIM_SERIAL_CONFIG_H_



// general enable flag to enable the him_serial functions
// set to 0 to disable
#define HIM_SERIAL_ENABLE          1



// general enable flag to enable default UART transceive function
// set to 0 to disable
#define HIM_SERIAL_TX_ENABLE       1       

// size of a transmit ring buffer
// The write functions fills up the ringbuffer and the transceive of the characters
// runs interrupt driver in the background
//
// When using the him_log library for UART output there is already a concept for
// direct and buffered UART output implemented. Using an additional tx buffer is not needed.
//
// Set the tx ringbuffer to be minimum size of 2 by default
#define HIM_SERIAL_TX_BUFFER_SIZE  2



// general enable flag to enable default UART receive functions
// set to 0 to disable
#define HIM_SERIAL_RX_ENABLE       1
// When overriding the UART RX interrupt routine the standard rx functionality and the rx buffer below is not be necassary.
// You may consider to set it to 0 when not needed (depending on your implementation of course)
// Overloading the rx interrupt by a custom interrupt function is still possible when default rx is disabled.

// size of a default receive ring buffer
// This buffer is only needed for the default rx functionality
// In general all received characters are captured in the UART RX interrupt routine
// and just copied into the RX ring buffer. You can read the ringbuffer in the main loop().
// A resonable size to queue up captured characters should be ~ 16 to 32.
#define HIM_SERIAL_RX_BUFFER_SIZE  16



#endif /* _HIM_SERIAL_CONFIG_H_ */