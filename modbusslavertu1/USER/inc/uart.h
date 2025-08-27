#ifndef UART_H
#define UART_H

#include "stm32f4xx_hal.h"
#include "modbusrtu.h"  
#include "string.h"


extern uint8_t dma_rxbuffer[BUFFERSIZE];
extern uint8_t dma_txbuffer[BUFFERSIZE];
extern UART_HandleTypeDef huart1;
extern DMA_HandleTypeDef hdma_usart1_rx;
extern DMA_HandleTypeDef hdma_usart1_tx;


void uart_init(void);

#endif
