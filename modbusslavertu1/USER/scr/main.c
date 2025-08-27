#include "stm32f4xx_hal.h"   
#include "uart.h"            
#include "modbusrtu.h"       
oid led_init(void) 

{ 
 GPIO_InitTypeDef gpio_init_struct; 
_CLK_ENABLE(); /* LED0 时钟使能 */ 
 LED1_GPIO_CLK_ENABLE(); /* LED1 时钟使能 */ 
 gpio_init_struct.Pin = LED0_GPIO_PIN; /* LED0 引脚 */ 
 gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP; /* 推挽输出 */ 
 gpio_init_struct.Pull = GPIO_PULLUP; /* 上拉 */ 
 gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH; /* 高速 */ 
 HAL_GPIO_Init(LED0_GPIO_PORT, &gpio_init_struct); /* 初始化 LED0 引脚 */ 
 gpio_init_struct.Pin = LED1_GPIO_PIN; /* LED1 引脚 */ 
 HAL_GPIO_Init(LED1_GPIO_PORT, &gpio_init_struct); /* 初始化 LED1 引脚 */ 


} 
int main(void)
{
    HAL_Init();              
    uart_init();             
	
    while (1) 
	{    
 
	// 若Modbus数据接收完成，则处理数据
	if (modbus.rx_complete) 
		process_modbus();  // 处理接收到的Modbus数据
	
	}
}

