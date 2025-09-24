#include "Timer.h"
#include "led.h" 
#include "usart.h"//串口 
#include "adc.h"
#include "key.h"
#include <string.h>

#include "myLinklist.h"
#include "myMalloc.h"

/////////////////////////////////////////////////////////////////////////////////////////////
//本程序只供学习使用，未经作者许可，不得用于其它任何用途
//红茶电子科技-红茶
//淘宝 https://shop119364888.taobao.com
//创建日期:2023/06/13
//版本：V1.2
//新增PWM功能
//版权所有，盗版必究。
/////////////////////////////////////////////////////////////////////////////////////////////


//TIM1 TIM2 TIM6 TIM7 TIM15 TIM6 


TIM_HandleTypeDef TIM1_Handler;      //定时器句柄
TIM_HandleTypeDef TIM2_Handler;      //定时器句柄
TIM_HandleTypeDef TIM6_Handler;      //定时器句柄
TIM_HandleTypeDef TIM7_Handler;      //定时器句柄
TIM_HandleTypeDef TIM15_Handler;      //定时器句柄
TIM_HandleTypeDef TIM16_Handler;      //定时器句柄

u16 TIM1_FLAG=0;
u16 TIM2_FLAG=0;
u16 TIM6_FLAG=0;
u16 TIM7_FLAG=0;
u16 TIM15_FLAG=0;
u16 TIM16_FLAG=0;

u16 TIM1_Timing=0;
u16 TIM2_Timing=0;
u16 TIM6_Timing=0;
u16 TIM7_Timing=0;
u16 TIM15_Timing=0;
u16 TIM16_Timing=0;




//DMA ADC
void TIM1_Init(u16 arr, u16 psc)
{
	  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
		TIM_OC_InitTypeDef sConfigOC = {0};
		TIM_MasterConfigTypeDef sMasterConfig = {0};
		
		
    TIM1_Handler.Instance = TIM1;                          	//通用定时器
		TIM1_Handler.Init.Period = arr-1;                        	//自动装载值
    TIM1_Handler.Init.Prescaler = psc-1;                     	//分频系数
    TIM1_Handler.Init.CounterMode = TIM_COUNTERMODE_UP;    	//向上计数器
    TIM1_Handler.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;//时钟分频因子
		TIM1_Handler.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    HAL_TIM_Base_Init(&TIM1_Handler);
//////////////////////////////////////////////////////////////////////////////////////////	
		sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
		if (HAL_TIM_ConfigClockSource(&TIM1_Handler, &sClockSourceConfig) != HAL_OK)
		{
				
		}
//////////////////////////////////////////////////////////////////////////////////////////		
		if (HAL_TIM_PWM_Init(&TIM1_Handler) != HAL_OK)
		{
			
		}
		sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
		sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
		if (HAL_TIMEx_MasterConfigSynchronization(&TIM1_Handler, &sMasterConfig) != HAL_OK)
		{
			
		}			
		sConfigOC.OCMode = TIM_OCMODE_PWM1;
		sConfigOC.Pulse = TIM1_Handler.Init.Period / 2; //重装载一半
		sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
		sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
		if (HAL_TIM_PWM_ConfigChannel(&TIM1_Handler, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
		{
			
		}
	
		HAL_TIM_Base_Stop_IT(&TIM1_Handler);	
    //HAL_TIM_Base_Start_IT(&TIM1_Handler);					//使能定时器和定时器更新中断：TIM_IT_UPDATE		
		
		HAL_TIM_PWM_Start(&TIM1_Handler,TIM_CHANNEL_2); //使能PWM输出  CUBE不自动生成这句，需要手动开启
		
		__HAL_TIM_ENABLE(&TIM1_Handler);	
}


//PWM
void TIM2_Init(u16 arr, u16 psc)
{
	  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
		TIM_OC_InitTypeDef sConfigOC = {0};
		TIM_MasterConfigTypeDef sMasterConfig = {0};
		
    TIM2_Handler.Instance = TIM2;                          	//通用定时器
		TIM2_Handler.Init.Period = arr-1;                        	//自动装载值
    TIM2_Handler.Init.Prescaler = psc-1;                     	//分频系数
    TIM2_Handler.Init.CounterMode = TIM_COUNTERMODE_UP;    	//向上计数器
    TIM2_Handler.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;//时钟分频因子
		TIM2_Handler.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
///////////////////////////////////////////////////////////////////////////////////////////////////////////
//    HAL_TIM_Base_Init(&TIM2_Handler);	
//		sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
//		if (HAL_TIM_ConfigClockSource(&TIM2_Handler, &sClockSourceConfig) != HAL_OK)
//		{
//				
//		}
///////////////////////////////////////////////////////////////////////////////////////////////////////////		
		if (HAL_TIM_PWM_Init(&TIM2_Handler) != HAL_OK)
		{
			
		}
///////////////////////////////////////////////////////////////////////////////////////////////////////////		
		sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
		sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
		if (HAL_TIMEx_MasterConfigSynchronization(&TIM2_Handler, &sMasterConfig) != HAL_OK)
		{
				
		}
///////////////////////////////////////////////////////////////////////////////////////////////////////////		
		//配置PWM
		sConfigOC.OCMode = TIM_OCMODE_PWM1;
		sConfigOC.Pulse = TIM2_Handler.Init.Period / 2; //重装载一半
		sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
		sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
		if (HAL_TIM_PWM_ConfigChannel(&TIM2_Handler, &sConfigOC, TIM_CHANNEL_2) != HAL_OK) //配置TIM2通道2
		{
			
		}	
		//HAL_TIM_PWM_Start(&TIM2_Handler,TIM_CHANNEL_2); //使能PWM输出  CUBE不自动生成这句，需要手动开启
		HAL_TIM_PWM_Stop(&TIM2_Handler,TIM_CHANNEL_2); //使能PWM输出  CUBE不自动生成这句，需要手动开启
		
		
		__HAL_TIM_ENABLE(&TIM2_Handler);	
}





/**
 * @brief	定时器底层驱动，时钟使能，引脚配置，此函数会被HAL_TIM_PWM_Init()调用
 *
 * @param   htim		定时器句柄
 *
 * @return  void
 */
void HAL_TIM_PWM_MspInit(TIM_HandleTypeDef *htim)
{
    GPIO_InitTypeDef GPIO_Initure;
    __HAL_RCC_TIM2_CLK_ENABLE();				//使能定时器2
    __HAL_RCC_GPIOB_CLK_ENABLE();				//开启GPIO时钟

    GPIO_Initure.Pin = GPIO_PIN_3; 
    GPIO_Initure.Mode = GPIO_MODE_AF_PP;  		//复用推挽输出
    GPIO_Initure.Pull = GPIO_PULLUP;        	//上拉
    GPIO_Initure.Speed = GPIO_SPEED_HIGH;   	//高速
    GPIO_Initure.Alternate = GPIO_AF1_TIM2;		//复用为TIM2_CH2
    HAL_GPIO_Init(GPIOB, &GPIO_Initure);
}

/**
 * @brief	设置TIM2通道1的占空比
 *
 * @param   compare		比较值
 *
 * @return  void
 */
void TIM_SetTIM2Compare1(u32 compare)
{
    TIM2->CCR1 = compare;
}

/**
 * @brief	设置TIM2通道2的占空比
 *
 * @param   compare		比较值
 *
 * @return  void
 */
void TIM_SetTIM2Compare2(u32 compare)
{
    TIM2->CCR2 = compare;
}







void TIM6_Init(u16 arr, u16 psc)
{
    TIM6_Handler.Instance = TIM6;                          	//通用定时器
	  TIM6_Handler.Init.Period = arr-1;                        	//自动装载值
    TIM6_Handler.Init.Prescaler = psc-1;                     	//分频系数
    TIM6_Handler.Init.CounterMode = TIM_COUNTERMODE_UP;    	//向上计数器
    TIM6_Handler.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;//时钟分频因子
    HAL_TIM_Base_Init(&TIM6_Handler);

		HAL_TIM_Base_Stop_IT(&TIM6_Handler);	
    //HAL_TIM_Base_Start_IT(&TIM6_Handler);					//使能定时器和定时器更新中断：TIM_IT_UPDATE		
	
		__HAL_TIM_ENABLE(&TIM6_Handler);	

}
void TIM7_Init(u16 arr, u16 psc)
{
    TIM7_Handler.Instance = TIM7;                          	//通用定时器
	  TIM7_Handler.Init.Period = arr-1;                        	//自动装载值
    TIM7_Handler.Init.Prescaler = psc-1;                     	//分频系数
    TIM7_Handler.Init.CounterMode = TIM_COUNTERMODE_UP;    	//向上计数器
    TIM7_Handler.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;//时钟分频因子
    HAL_TIM_Base_Init(&TIM7_Handler);

    HAL_TIM_Base_Start_IT(&TIM7_Handler);					//使能定时器和定时器更新中断：TIM_IT_UPDATE
	
		__HAL_TIM_DISABLE(&TIM7_Handler);//关TIM		
}

void TIM15_Init(u16 arr, u16 psc)
{
    TIM15_Handler.Instance = TIM15;                          	//通用定时器
	  TIM15_Handler.Init.Period = arr-1;                        	//自动装载值
    TIM15_Handler.Init.Prescaler = psc-1;                     	//分频系数
    TIM15_Handler.Init.CounterMode = TIM_COUNTERMODE_UP;    	//向上计数器
    TIM15_Handler.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;//时钟分频因子
    HAL_TIM_Base_Init(&TIM15_Handler);

    HAL_TIM_Base_Start_IT(&TIM15_Handler);					//使能定时器和定时器更新中断：TIM_IT_UPDATE
	
		//__HAL_TIM_DISABLE(&TIM15_Handler);//关TIM
		__HAL_TIM_ENABLE(&TIM15_Handler);	
	
}



//定时器底册驱动，开启时钟，设置中断优先级
//此函数会被HAL_TIM_Base_Init()函数调用
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{
		if(htim->Instance == TIM1)
    {
        __HAL_RCC_TIM1_CLK_ENABLE();            //使能TIM2时钟
        HAL_NVIC_SetPriority(TIM1_UP_TIM16_IRQn, 3, 3);  //设置中断优先级，抢占优先级1，子优先级3
				
				//HAL_NVIC_EnableIRQ(TIM1_UP_TIM16_IRQn);   //开启ITM1中断
				HAL_NVIC_DisableIRQ(TIM1_UP_TIM16_IRQn);         //关中断
    }	
	  if(htim->Instance == TIM2)
    {
        __HAL_RCC_TIM2_CLK_ENABLE();            //使能TIM2时钟
        HAL_NVIC_SetPriority(TIM2_IRQn, 3, 3);  //设置中断优先级，抢占优先级1，子优先级3
        
				//HAL_NVIC_EnableIRQ(TIM2_IRQn);          //开启ITM2中断
				HAL_NVIC_DisableIRQ(TIM2_IRQn);         //关中断
    }
    else if(htim->Instance == TIM6)
    {
        __HAL_RCC_TIM6_CLK_ENABLE();            //使能TIM6时钟
        HAL_NVIC_SetPriority(TIM6_IRQn, 3, 3);  //设置中断优先级，抢占优先级1，子优先级3
        
				HAL_NVIC_EnableIRQ(TIM6_IRQn);          //开启ITM6中断
			  //HAL_NVIC_DisableIRQ(TIM6_IRQn);          //开启ITM6中断
    }
		else if(htim->Instance == TIM7)
    {
        __HAL_RCC_TIM7_CLK_ENABLE();            //使能TIM7时钟
        HAL_NVIC_SetPriority(TIM7_IRQn, 3, 3);  //设置中断优先级，抢占优先级1，子优先级3
        
				HAL_NVIC_EnableIRQ(TIM7_IRQn);          //开启ITM7中断
				//HAL_NVIC_DisableIRQ(TIM7_IRQn);          //开启ITM7中断
    }
		else if(htim->Instance == TIM15)
    {
        __HAL_RCC_TIM15_CLK_ENABLE();            //使能TIM7时钟
        HAL_NVIC_SetPriority(TIM1_BRK_TIM15_IRQn, 3, 3);  //设置中断优先级，抢占优先级1，子优先级3
        
				HAL_NVIC_EnableIRQ(TIM1_BRK_TIM15_IRQn);          //开启ITM7中断
				//HAL_NVIC_DisableIRQ(TIM1_BRK_TIM15_IRQn);          //开启ITM7中断
    }
}



////定时器中断服务函数 函数中处理事件
void TIM1_BRK_TIM15_IRQHandler(void)
{
		if (__HAL_TIM_GET_IT_SOURCE(&TIM15_Handler, TIM_IT_UPDATE) != RESET)
		{
				TIM15_FLAG++;
				TIM15_Timing++;

			#if USE_LED2 == 1
				LED_2_TogglePin;
			#else
				LED_1_TogglePin;
			#endif	
			
				__HAL_TIM_CLEAR_IT(&TIM15_Handler, TIM_IT_UPDATE);
		}			
}


//定时器中断服务程序
void TIM6_IRQHandler(void)
{
		s8 res;

		if (__HAL_TIM_GET_IT_SOURCE(&TIM6_Handler, TIM_IT_UPDATE) != RESET)
		{
/////////////////////////////////////////////////////////////////////////////////////////////////////				
				USART2_TIME++;
				if(USART2_TIME>=50)// 解包
				{		
						USART2_TIME=0;
						if(USART2_RX_LEN>0)
						{
								res =  LinkList_Add_Area2(SRAMIN,UART2_LinkList,USART2_RX_BUF,USART2_RX_LEN);
								if(res ==LINKLIST_RETURN_OK)
								{
										//Main_printf("len %d ",USART2_RX_LEN);	
								}
								USART2_RX_LEN=0;
						}
				}	
/////////////////////////////////////////////////////////////////////////////////////////////////////				
				__HAL_TIM_CLEAR_IT(&TIM6_Handler, TIM_IT_UPDATE);
		}			
}

void TIM7_IRQHandler(void)
{
		if (__HAL_TIM_GET_IT_SOURCE(&TIM7_Handler, TIM_IT_UPDATE) != RESET)
		{
				__HAL_TIM_CLEAR_IT(&TIM7_Handler, TIM_IT_UPDATE);

				TIM7->CNT=KEYDOWNLONGTIME; //长按键

				__HAL_TIM_DISABLE(&TIM7_Handler);//TIM	
		}			
}










