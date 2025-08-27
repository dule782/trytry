//#include "tim.h"
//#include "uart.h"
//#include "Modbus_Master.h"


//TIM_HandleTypeDef g_timx_handle; 

//void tim_timx_int_init(uint16_t arr, uint16_t psc)
//{
//	__HAL_RCC_TIM3_CLK_ENABLE();                             
//    g_timx_handle.Instance = TIMX_INT;                
//    g_timx_handle.Init.Prescaler = psc;                     
//    g_timx_handle.Init.CounterMode = TIM_COUNTERMODE_UP;   
//    g_timx_handle.Init.Period = arr;                        
//    HAL_TIM_Base_Init(&g_timx_handle);
//    
//    HAL_NVIC_SetPriority(TIMX_INT_IRQn, 1, 3);        
//    HAL_NVIC_EnableIRQ(TIMX_INT_IRQn);                 

//	//开启中断
//    HAL_TIM_Base_Start_IT(&g_timx_handle);                  
//}

////100us
//void TIMX_INT_IRQHandler(void)
//{
//    if(__HAL_TIM_GET_FLAG(&g_timx_handle, TIM_FLAG_UPDATE) != RESET)
//    {
//        UartWatch();
//		// 处理 Modbus 任务
////        ModbusMaster_Task();
////		HAL_GPIO_TogglePin(GPIOF,GPIO_PIN_9);
//        __HAL_TIM_CLEAR_IT(&g_timx_handle, TIM_IT_UPDATE);  /* 清除定时器溢出中断标志位 */
//    }
//}

