/*
 * Button.h
 *
 *  Created on: May 27, 2025
 *      Author: truon
 */

#ifndef BUTTON_H_
#define BUTTON_H_


#include "main.h"

typedef struct
{
	uint8_t btn_current;
	uint8_t btn_last;
	uint8_t btn_filter;
	uint8_t is_debouncing;
	uint32_t time_debounce;
	uint32_t time_start_press;
	uint8_t is_press_timeout;
	GPIO_TypeDef *GPIOx;
	uint16_t GPIO_Pin;
}Button_TypeDef;
void button_handle(Button_TypeDef *ButtonX);
void button_init(Button_TypeDef *ButtonX, GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);
#endif /* BUTTON_H_ */
//=======================Var button================//


