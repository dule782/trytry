#include "modbusrtu.h"
#include "uart.h"
#include <string.h>

// Modbus结构体初始化（全局变量）
modbusrtu_info modbus = {
    .rx_len = 0,
    .rx_complete = 0
};

// 保持寄存器表：[从机地址][寄存器地址]，16位数据
uint16_t canshu_table[MAX_SLAVE_NUM][CANSHU_COUNT] = {0};

// CRC16校验函数（Modbus RTU标准，多项式0xA001）
uint16_t modbus_crc16(uint8_t *buf, uint16_t len)
{
    uint16_t crc = 0xFFFF;  // 初始值
    for (uint16_t i = 0; i < len; i++)
    {
        crc ^= buf[i];  // 异或当前字节
        for (uint8_t j = 0; j < 8; j++)  // 逐位处理
        {
            crc = (crc & 0x0001) ? ((crc >> 1) ^ 0xA001) : (crc >> 1);
        }
    }
    return crc;  // 返回CRC（低字节在前，高字节在后）
}

// 03功能码：读取保持寄存器（标准响应格式）
void modbus03(uint8_t slave_adress)
{
    if (modbus.rx_len < 6) return;  // 最小帧长检查（地址1+功能1+起始地址2+数量2）

    // 解析请求帧：起始地址（2字节）、寄存器数量（2字节）
    uint16_t start_addr = (modbus.modbusrtu_rxbuf[2] << 8) | modbus.modbusrtu_rxbuf[3];
    uint16_t reg_count = (modbus.modbusrtu_rxbuf[4] << 8) | modbus.modbusrtu_rxbuf[5];

    // 合法性检查：从机地址、寄存器地址范围、数量非0
    if (slave_adress >= MAX_SLAVE_NUM || 
        start_addr + reg_count > CANSHU_COUNT || 
        reg_count == 0)
    {
        // 异常响应：地址+0x83（异常功能码）+0x02（非法地址）+CRC
        modbus.modbusrtu_txbuf[0] = slave_adress;
        modbus.modbusrtu_txbuf[1] = 0x83;
        modbus.modbusrtu_txbuf[2] = 0x02;
        uint16_t crc = modbus_crc16(modbus.modbusrtu_txbuf, 3);
        modbus.modbusrtu_txbuf[3] = crc & 0xFF;
        modbus.modbusrtu_txbuf[4] = crc >> 8;
        HAL_UART_Transmit_DMA(&huart1, modbus.modbusrtu_txbuf, 5);
        return;
    }

    // 构建正常响应：地址+功能码+数据字节数+寄存器数据+CRC
    uint8_t tx_len = 3 + reg_count * 2;  // 3=地址1+功能1+字节数1，数据=数量×2字节
    modbus.modbusrtu_txbuf[0] = slave_adress;
    modbus.modbusrtu_txbuf[1] = 0x03;
    modbus.modbusrtu_txbuf[2] = reg_count * 2;  // 数据总字节数

    // 填充寄存器数据（Modbus大端模式：高字节在前）
    for (uint16_t i = 0; i < reg_count; i++)
    {
        modbus.modbusrtu_txbuf[3 + i * 2] = (canshu_table[slave_adress][start_addr + i] >> 8) & 0xFF;  // 高字节
        modbus.modbusrtu_txbuf[4 + i * 2] = canshu_table[slave_adress][start_addr + i] & 0xFF;          // 低字节
    }

    // 计算CRC并发送
    uint16_t crc = modbus_crc16(modbus.modbusrtu_txbuf, tx_len);
    modbus.modbusrtu_txbuf[tx_len] = crc & 0xFF;
    modbus.modbusrtu_txbuf[tx_len + 1] = crc >> 8;
    HAL_UART_Transmit_DMA(&huart1, modbus.modbusrtu_txbuf, tx_len + 2);
}

// 06功能码：写入单个保持寄存器（标准响应格式：回传请求帧）
void modbus06(uint8_t slave_adress)
{
    if (modbus.rx_len < 6) return;  // 最小帧长检查（地址1+功能1+地址2+值2）

    // 解析请求帧：寄存器地址、寄存器值
    uint16_t reg_addr = (modbus.modbusrtu_rxbuf[2] << 8) | modbus.modbusrtu_rxbuf[3];
    uint16_t reg_val = (modbus.modbusrtu_rxbuf[4] << 8) | modbus.modbusrtu_rxbuf[5];

    // 合法性检查
    if (slave_adress >= MAX_SLAVE_NUM || reg_addr >= CANSHU_COUNT)
    {
        // 异常响应：地址+0x86+0x02+CRC
        modbus.modbusrtu_txbuf[0] = slave_adress;
        modbus.modbusrtu_txbuf[1] = 0x86;
        modbus.modbusrtu_txbuf[2] = 0x02;
        uint16_t crc = modbus_crc16(modbus.modbusrtu_txbuf, 3);
        modbus.modbusrtu_txbuf[3] = crc & 0xFF;
        modbus.modbusrtu_txbuf[4] = crc >> 8;
        HAL_UART_Transmit_DMA(&huart1, modbus.modbusrtu_txbuf, 5);
        return;
    }

    // 写入寄存器值
    canshu_table[slave_adress][reg_addr] = reg_val;

    // 响应帧=原请求帧（地址1+功能1+地址2+值2+CRC2）
    memcpy(modbus.modbusrtu_txbuf, modbus.modbusrtu_rxbuf, 6);  // 拷贝请求帧前6字节
    uint16_t crc = modbus_crc16(modbus.modbusrtu_txbuf, 6);    // 重新计算CRC（确保一致性）
    modbus.modbusrtu_txbuf[6] = crc & 0xFF;                    // CRC低字节
    modbus.modbusrtu_txbuf[7] = crc >> 8;                     // CRC高字节
    HAL_UART_Transmit_DMA(&huart1, modbus.modbusrtu_txbuf, 8); // 发送8字节响应
}

// 10功能码：写入多个保持寄存器（标准响应格式）
void modbus10(uint8_t slave_adress)
{
    if (modbus.rx_len < 7) return;  // 最小帧长检查（地址1+功能1+起始地址2+数量2+数据字节数1）

    // 解析请求帧：起始地址、寄存器数量、数据字节数
    uint16_t start_addr = (modbus.modbusrtu_rxbuf[2] << 8) | modbus.modbusrtu_rxbuf[3];
    uint16_t reg_count = (modbus.modbusrtu_rxbuf[4] << 8) | modbus.modbusrtu_rxbuf[5];
    uint8_t data_len = modbus.modbusrtu_rxbuf[6];

    // 合法性检查：从机地址、寄存器范围、数据字节数匹配（数量×2）
    if (slave_adress >= MAX_SLAVE_NUM || 
        start_addr + reg_count > CANSHU_COUNT || 
        reg_count == 0 || 
        data_len != reg_count * 2)
    {
        // 异常响应：地址+0x90（异常功能码）+0x02+CRC
        modbus.modbusrtu_txbuf[0] = slave_adress;
        modbus.modbusrtu_txbuf[1] = 0x90;
        modbus.modbusrtu_txbuf[2] = 0x02;
        uint16_t crc = modbus_crc16(modbus.modbusrtu_txbuf, 3);
        modbus.modbusrtu_txbuf[3] = crc & 0xFF;
        modbus.modbusrtu_txbuf[4] = crc >> 8;
        HAL_UART_Transmit_DMA(&huart1, modbus.modbusrtu_txbuf, 5);
        return;
    }

    // 写入多个寄存器（数据从第7字节开始，大端模式）
    for (uint16_t i = 0; i < reg_count; i++)
    {
        canshu_table[slave_adress][start_addr + i] = 
            (modbus.modbusrtu_rxbuf[7 + i * 2] << 8) |  // 高字节
            modbus.modbusrtu_rxbuf[8 + i * 2];          // 低字节
    }

    // 构建响应帧：地址+功能码+起始地址2字节+寄存器数量2字节+CRC
    modbus.modbusrtu_txbuf[0] = slave_adress;
    modbus.modbusrtu_txbuf[1] = 0x10;
    modbus.modbusrtu_txbuf[2] = (start_addr >> 8) & 0xFF;  // 起始地址高字节
    modbus.modbusrtu_txbuf[3] = start_addr & 0xFF;          // 起始地址低字节
    modbus.modbusrtu_txbuf[4] = (reg_count >> 8) & 0xFF;    // 数量高字节
    modbus.modbusrtu_txbuf[5] = reg_count & 0xFF;          // 数量低字节

    // 计算CRC并发送
    uint16_t crc = modbus_crc16(modbus.modbusrtu_txbuf, 6);
    modbus.modbusrtu_txbuf[6] = crc & 0xFF;
    modbus.modbusrtu_txbuf[7] = crc >> 8;
    HAL_UART_Transmit_DMA(&huart1, modbus.modbusrtu_txbuf, 8);
}

// Modbus数据处理入口（在main循环中调用）
void process_modbus(void)
{
    if (!modbus.rx_complete) return;  // 未接收完成则退出

    // 1. CRC校验（接收帧的最后2字节是CRC，需排除后计算）
    uint16_t received_crc = (modbus.modbusrtu_rxbuf[modbus.rx_len - 1] << 8) | 
                            modbus.modbusrtu_rxbuf[modbus.rx_len - 2];
    uint16_t calculated_crc = modbus_crc16(modbus.modbusrtu_rxbuf, modbus.rx_len - 2);

    if (received_crc != calculated_crc)  // CRC校验失败，不响应
    {
        modbus.rx_complete = 0;
        return;
    }

    // 2. 从机地址匹配（当前设备仅处理目标地址为自身的帧）
    uint8_t target_slave = modbus.modbusrtu_rxbuf[0];
    if (target_slave >= MAX_SLAVE_NUM)  // 地址超出范围，不响应
    {
        modbus.rx_complete = 0;
        return;
    }

    // 3. 处理对应功能码
    switch (modbus.modbusrtu_rxbuf[1])
    {
        case 0x03:
            modbus03(target_slave);
            break;
        case 0x06:
            modbus06(target_slave);
            break;
        case 0x10:
            modbus10(target_slave);
            break;
        default:
            // 不支持的功能码：响应“0x80+原功能码”+0x01
            modbus.modbusrtu_txbuf[0] = target_slave;
            modbus.modbusrtu_txbuf[1] = 0x80 | modbus.modbusrtu_rxbuf[1];
            modbus.modbusrtu_txbuf[2] = 0x01;
            uint16_t crc = modbus_crc16(modbus.modbusrtu_txbuf, 3);
            modbus.modbusrtu_txbuf[3] = crc & 0xFF;
            modbus.modbusrtu_txbuf[4] = crc >> 8;
            HAL_UART_Transmit_DMA(&huart1, modbus.modbusrtu_txbuf, 5);
            break;
    }

    modbus.rx_complete = 0;  // 处理完成，清除接收标志
}
