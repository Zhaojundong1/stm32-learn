/*
 * uart_ringbuf.h
 *
 *  Created on: Dec 10, 2026
 *      Author: tao
 */

#ifndef INC_UART_RINGBUF_H_
#define INC_UART_RINGBUF_H_

#include "stm32f1xx_hal.h"

#define RX_BUF_SIZE 256

extern uint8_t  dma_rx[RX_BUF_SIZE];
extern uint8_t  ring_buf[RX_BUF_SIZE];
extern volatile uint16_t ring_head;
extern volatile uint16_t ring_tail;


#endif /* INC_UART_RINGBUF_H_ */
