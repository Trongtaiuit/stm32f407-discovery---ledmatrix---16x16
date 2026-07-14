/*
 * Button.c
 *
 *  Created on: May 27, 2025
 *      Author: truon
 */
#include "Button.h"

//=======================Var button================//

__weak void btn_pressing_callback(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin){}
__weak void btn_press_short_callback(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin){}
__weak void btn_release_callback(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin){}
__weak void btn_press_timeout_callback(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin){}
__weak void button_handle(Button_TypeDef *ButtonX )
{
	uint8_t sta = HAL_GPIO_ReadPin(ButtonX->GPIOx, ButtonX->GPIO_Pin);
	if(sta != ButtonX->btn_filter)
	{
		ButtonX->btn_filter = sta;
		ButtonX->is_debouncing = 1;
		ButtonX->time_debounce = HAL_GetTick();
	}
	//============Tin Hieu Da Xac Lap========================//
	if(ButtonX->is_debouncing && (HAL_GetTick() - ButtonX->time_debounce))
	{
		ButtonX->btn_current = ButtonX->btn_filter;
		ButtonX->is_debouncing = 0;
	}
	//============Xu ly nhan nha============================//
	if (ButtonX->btn_current != ButtonX->btn_last)
	{
		if(ButtonX->btn_current == 0){
			ButtonX->is_press_timeout = 1;
			btn_pressing_callback(ButtonX->GPIOx, ButtonX->GPIO_Pin);
			ButtonX->time_start_press = HAL_GetTick();
		}
		else
		{
			if(HAL_GetTick() - ButtonX->time_start_press <= 1000)
			{
				btn_press_short_callback(ButtonX->GPIOx, ButtonX->GPIO_Pin);
			}
			btn_release_callback(ButtonX->GPIOx, ButtonX->GPIO_Pin);
			ButtonX->is_press_timeout = 0;
		}
		ButtonX->btn_last = ButtonX->btn_current;
	}
	//=======================Xu li nhan giu ================//
	if(ButtonX->is_press_timeout && (HAL_GetTick() - ButtonX->time_start_press >= 3000))
	{
		btn_press_timeout_callback(ButtonX->GPIOx, ButtonX->GPIO_Pin);
		ButtonX->is_press_timeout = 0;
	}
}
void button_init(Button_TypeDef *ButtonX, GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
	ButtonX->GPIOx = GPIOx;
	ButtonX->GPIO_Pin = GPIO_Pin;

}
