#ifndef MODBUSRTU_H
#define MODBUSRTU_H

#include "stm32f4xx_hal.h"

// 配置参数：寄存器数量、缓冲区大小
#define CANSHU_COUNT    6       // 单个从机的保持寄存器数量
#define BUFFERSIZE      128     // 数据缓冲区大小（避免与uart.h冲突）
#define MAX_SLAVE_NUM   5       // 最大从机地址数

// Modbus信息结构体：存储接收/发送状态与数据
typedef struct {
    uint8_t modbusrtu_rxbuf[BUFFERSIZE];  // 接收缓冲区
    uint8_t modbusrtu_txbuf[BUFFERSIZE];  // 发送缓冲区
    uint16_t rx_len;                      // 接收数据长度
    uint8_t rx_complete;                  // 接收完成标志（0：未完成，1：完成）
} modbusrtu_info;

// 外部变量声明
extern modbusrtu_info modbus;
extern uint16_t canshu_table[MAX_SLAVE_NUM][CANSHU_COUNT];  // 寄存器表

// 函数声明
uint16_t modbus_crc16(uint8_t *buf, uint16_t len);
void modbus03(uint8_t slave_adress);    // 读取保持寄存器
void modbus06(uint8_t slave_adress);    // 写入单个保持寄存器
void modbus10(uint8_t slave_adress);    // 写入多个保持寄存器
void process_modbus(void);              // Modbus数据处理入口

#endif
