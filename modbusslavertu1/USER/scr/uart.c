#include "uart.h"

// 定义DMA缓冲区（与modbusrtu.h的BUFFERSIZE一致）
uint8_t dma_rxbuffer[BUFFERSIZE] = {0};
uint8_t dma_txbuffer[BUFFERSIZE] = {0};

// 外设句柄初始化（避免野指针）
DMA_HandleTypeDef hdma_usart1_rx = {0};
DMA_HandleTypeDef hdma_usart1_tx = {0};
UART_HandleTypeDef huart1 = {0};

void uart_init(void)
{
    // 1. GPIO配置（PA9=TX，PA10=RX）
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();  // 使能GPIOA时钟
    
    GPIO_InitStruct.Pin = GPIO_PIN_9 | GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;       // 复用推挽（TX）+ 复用输入（RX）
    GPIO_InitStruct.Pull = GPIO_NOPULL;           // 无上下拉（Modbus RTU通常不使用）
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART1;  // USART1复用映射（AF7）
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    // 2. USART1配置
    __HAL_RCC_USART1_CLK_ENABLE();
    huart1.Instance = USART1;
    huart1.Init.BaudRate = 115200;                // 波特率（需与主机匹配）
    huart1.Init.WordLength = UART_WORDLENGTH_8B;  // 8位数据位
    huart1.Init.StopBits = UART_STOPBITS_1;       // 1位停止位
    huart1.Init.Parity = UART_PARITY_NONE;        // 无校验（Modbus RTU默认）
    huart1.Init.Mode = UART_MODE_TX_RX;           // 收发模式
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;  // 无硬件流控
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart1);

    // 3. USART1空闲中断配置（用于判断Modbus帧结束）
    __HAL_UART_ENABLE_IT(&huart1, UART_IT_IDLE);  // 使能空闲中断
    HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);      // 中断优先级（主0，子0）
    HAL_NVIC_EnableIRQ(USART1_IRQn);              // 使能中断

    // 4. DMA配置（DMA2：USART1_RX=Stream2，USART1_TX=Stream7，通道4）
    __HAL_RCC_DMA2_CLK_ENABLE();  // 使能DMA2时钟

    // 4.1 DMA接收配置（外设→内存）
    hdma_usart1_rx.Instance = DMA2_Stream2;
    hdma_usart1_rx.Init.Channel = DMA_CHANNEL_4;
    hdma_usart1_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma_usart1_rx.Init.PeriphInc = DMA_PINC_DISABLE;  // 外设地址不自增（USART_DR固定）
    hdma_usart1_rx.Init.MemInc = DMA_MINC_ENABLE;      // 内存地址自增（缓冲区）
    hdma_usart1_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;  // 外设1字节对齐
    hdma_usart1_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;     // 内存1字节对齐
    hdma_usart1_rx.Init.Mode = DMA_NORMAL;              // 正常模式（非循环，避免覆盖数据）
    hdma_usart1_rx.Init.Priority = DMA_PRIORITY_MEDIUM;// 中等优先级
    hdma_usart1_rx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    HAL_DMA_Init(&hdma_usart1_rx);
    
    __HAL_LINKDMA(&huart1, hdmarx, hdma_usart1_rx);  // 关联串口与DMA接收

    // 4.2 DMA发送配置（内存→外设）
    hdma_usart1_tx.Instance = DMA2_Stream7;
    hdma_usart1_tx.Init.Channel = DMA_CHANNEL_4;
    hdma_usart1_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
    hdma_usart1_tx.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_usart1_tx.Init.MemInc = DMA_MINC_ENABLE;
    hdma_usart1_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_usart1_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdma_usart1_tx.Init.Mode = DMA_NORMAL;
    hdma_usart1_tx.Init.Priority = DMA_PRIORITY_MEDIUM;
    hdma_usart1_tx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
	HAL_DMA_Init(&hdma_usart1_tx);
    __HAL_LINKDMA(&huart1, hdmatx, hdma_usart1_tx);  // 关联串口与DMA发送

    // 5. 启动DMA接收（初始填充缓冲区）
    __HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);  // 禁用半传输中断（仅用空闲中断）
    HAL_UART_Receive_DMA(&huart1, dma_rxbuffer, BUFFERSIZE);
}

// USART1中断处理函数（空闲中断触发）
void USART1_IRQHandler(void)
{
    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_IDLE) != RESET)  // 检查空闲标志
    {
        __HAL_UART_CLEAR_IDLEFLAG(&huart1);  // 清除标志（避免重复触发）
        HAL_UART_DMAStop(&huart1);           // 停止DMA接收（防止数据覆盖）
        // 计算接收长度：缓冲区总大小 - DMA剩余计数器
        modbus.rx_len = BUFFERSIZE - __HAL_DMA_GET_COUNTER(&hdma_usart1_rx);
        if (modbus.rx_len > 0)  // 仅当有数据时拷贝
        {
            memcpy(modbus.modbusrtu_rxbuf, dma_rxbuffer, modbus.rx_len);
            modbus.rx_complete = 1;  // 设置接收完成标志
        }
        // 重新初始化缓冲区并启动DMA（准备下一次接收）
        memset(dma_rxbuffer, 0, BUFFERSIZE);
        HAL_UART_Receive_DMA(&huart1, dma_rxbuffer, BUFFERSIZE);
    }
    HAL_UART_IRQHandler(&huart1);  // HAL库标准中断处理（必须调用）
}

// DMA2接收流中断处理（HAL库回调入口）
void DMA2_Stream2_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hdma_usart1_rx);
}

// DMA2发送流中断处理（HAL库回调入口）
void DMA2_Stream7_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hdma_usart1_tx);
}
