/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "i2c.h"
#include "i2s.h"
#include "spi.h"
#include "tim.h"
#include "usb_host.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "math.h"
#include "string.h"
#include "stdlib.h"
#include "Button.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

uint16_t adc_value[1];

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void MX_USB_HOST_Process(void);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#define MAX_LED 256
#define USE_BRIGHTNESS 45
#define PI 3.14159265

uint8_t LED_Data[MAX_LED][4];
uint8_t LED_Mod[MAX_LED][4]; //
uint16_t pwmData[(24*MAX_LED)+50];


int dataSentFlag = 0;

void Set_LED (int LEDnum, int Red, int Green, int Blue){
	LED_Data[LEDnum][0] = LEDnum;
	LED_Data[LEDnum][1] = Green;
	LED_Data[LEDnum][2] = Red;
	LED_Data[LEDnum][3] = Blue;
}

void Set_Brightness (int brightness)  // 0-45
{
#if USE_BRIGHTNESS

	if (brightness > 45) brightness = 45;
	for (int i=0; i<MAX_LED; i++)
	{
		LED_Mod[i][0] = LED_Data[i][0];
		for (int j=1; j<4; j++)
		{
			float angle = 90-brightness;  // in degrees
			angle = angle*PI / 180;  // in rad
			LED_Mod[i][j] = (LED_Data[i][j])/(tan(angle));
		}
	}
#endif
}

void WS2812_Send (void)
{
	uint32_t indx=0;
	uint32_t color;

	for (int i= 0; i<MAX_LED; i++)
	{
#if USE_BRIGHTNESS
		color = ((LED_Mod[i][1]<<16) | (LED_Mod[i][2]<<8) | (LED_Mod[i][3]));
#else
		color = ((LED_Data[i][1]<<16) | (LED_Data[i][2]<<8) | (LED_Data[i][3]));
#endif

		for (int i=23; i>=0; i--)
		{
			if (color&(1<<i))
			{
				pwmData[indx] = 60;  // 2/3 of 90
			}

			else pwmData[indx] = 30;  // 1/3 of 90

			indx++;
		}
	}

	for (int i=0; i<50; i++)
	{
		pwmData[indx] = 0;
		indx++;
	}

	HAL_TIM_PWM_Start_DMA(&htim1, TIM_CHANNEL_1, (uint32_t *)pwmData, indx);
	while (!dataSentFlag){};
	dataSentFlag = 0;
}

void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim) {
    if (htim == &htim1) {
        HAL_TIM_PWM_Stop_DMA(&htim1, TIM_CHANNEL_1);
        dataSentFlag = 1;
    }
}

uint8_t Off_LED(){
	for(int i = 0; i < 256; i++){
		Set_LED(i, 0, 0, 0);
	}
		Set_Brightness(0);
		WS2812_Send();
		return 1;
}
//----------------------------------EFFECT_Single_Color-----------------------------------//
uint8_t Effect_Color_Led(int Led, int Brightness, uint8_t R, uint8_t G, uint8_t B)
{
    for(int i = 0; i < Led; i++) {
        Set_LED(i, R, G, B);
    }
    Set_Brightness(Brightness);
    WS2812_Send();
    return 1;
}

uint8_t Effect_BLACK(int Led, int Brightness)       { return Effect_Color_Led(Led, Brightness,   0,   0,   0); }
uint8_t Effect_WHITE(int Led, int Brightness)       { return Effect_Color_Led(Led, Brightness, 255, 255, 255); }
uint8_t Effect_RED(int Led, int Brightness)         { return Effect_Color_Led(Led, Brightness, 255,   0,   0); }
uint8_t Effect_GREEN(int Led, int Brightness)       { return Effect_Color_Led(Led, Brightness,   0, 255,   0); }
uint8_t Effect_BLUE(int Led, int Brightness)        { return Effect_Color_Led(Led, Brightness,   0,   0, 255); }
uint8_t Effect_CYAN(int Led, int Brightness)        { return Effect_Color_Led(Led, Brightness,   0, 255, 255); }
uint8_t Effect_MAGENTA(int Led, int Brightness)     { return Effect_Color_Led(Led, Brightness, 255,   0, 255); }
uint8_t Effect_YELLOW(int Led, int Brightness)      { return Effect_Color_Led(Led, Brightness, 255, 255,   0); }
uint8_t Effect_ORANGE(int Led, int Brightness)      { return Effect_Color_Led(Led, Brightness, 255, 165,   0); }
uint8_t Effect_PINK(int Led, int Brightness)        { return Effect_Color_Led(Led, Brightness, 255, 192, 203); }
uint8_t Effect_PURPLE(int Led, int Brightness)      { return Effect_Color_Led(Led, Brightness, 128,   0, 128); }
uint8_t Effect_TEAL(int Led, int Brightness)        { return Effect_Color_Led(Led, Brightness,   0, 128, 128); }
uint8_t Effect_LIME(int Led, int Brightness)        { return Effect_Color_Led(Led, Brightness,   0, 255,   0); }
uint8_t Effect_AQUA(int Led, int Brightness)        { return Effect_Color_Led(Led, Brightness,   0, 255, 255); }
uint8_t Effect_MAROON(int Led, int Brightness)      { return Effect_Color_Led(Led, Brightness, 128,   0,   0); }
uint8_t Effect_NAVY(int Led, int Brightness)        { return Effect_Color_Led(Led, Brightness,   0,   0, 128); }
uint8_t Effect_OLIVE(int Led, int Brightness)       { return Effect_Color_Led(Led, Brightness, 128, 128,   0); }
uint8_t Effect_SILVER(int Led, int Brightness)      { return Effect_Color_Led(Led, Brightness, 192, 192, 192); }
uint8_t Effect_GRAY(int Led, int Brightness)        { return Effect_Color_Led(Led, Brightness, 128, 128, 128); }
uint8_t Effect_SKYBLUE(int Led, int Brightness)     { return Effect_Color_Led(Led, Brightness, 135, 206, 235); }
uint8_t Effect_VIOLET(int Led, int Brightness)      { return Effect_Color_Led(Led, Brightness, 138,  43, 226); }
uint8_t Effect_BROWN(int Led, int Brightness)       { return Effect_Color_Led(Led, Brightness, 165,  42,  42); }
uint8_t Effect_GOLD(int Led, int Brightness)        { return Effect_Color_Led(Led, Brightness, 255, 215,   0); }
uint8_t Effect_TAN(int Led, int Brightness)         { return Effect_Color_Led(Led, Brightness, 210, 180, 140); }
uint8_t Effect_FORESTGREEN(int Led, int Brightness) { return Effect_Color_Led(Led, Brightness,  34, 139,  34); }
uint8_t Effect_SEAGREEN(int Led, int Brightness)    { return Effect_Color_Led(Led, Brightness,  46, 139,  87); }
uint8_t Effect_CRIMSON(int Led, int Brightness)     { return Effect_Color_Led(Led, Brightness, 220,  20,  60); }
uint8_t Effect_LAVENDER(int Led, int Brightness)    { return Effect_Color_Led(Led, Brightness, 230, 230, 250); }
uint8_t Effect_INDIGO(int Led, int Brightness)      { return Effect_Color_Led(Led, Brightness,  75,   0, 130); }
uint8_t Effect_DARKORANGE(int Led, int Brightness)  { return Effect_Color_Led(Led, Brightness, 255, 140,   0); }
uint8_t Effect_CHOCOLATE(int Led, int Brightness)   { return Effect_Color_Led(Led, Brightness, 210, 105,  30); }
uint8_t Effect_FIREBRICK(int Led, int Brightness)   { return Effect_Color_Led(Led, Brightness, 178,  34,  34); }
uint8_t Effect_CORAL(int Led, int Brightness)       { return Effect_Color_Led(Led, Brightness, 255, 127,  80); }
uint8_t Effect_TOMATO(int Led, int Brightness)      { return Effect_Color_Led(Led, Brightness, 255,  99,  71); }

typedef enum {
    LED_OFF,
    LED_WHITE,
    LED_RED,
    LED_GREEN,
    LED_BLUE,
    LED_CYAN,
    LED_MAGENTA,
    LED_YELLOW,
    LED_ORANGE,
    LED_PINK,
    LED_PURPLE,
    LED_TEAL,
    LED_LIME,
    LED_AQUA,
    LED_MAROON,
    LED_NAVY,
    LED_OLIVE,
    LED_SILVER,
    LED_GRAY,
    LED_SKYBLUE,
    LED_VIOLET,
    LED_BROWN,
    LED_GOLD,
    LED_TAN,
    LED_FORESTGREEN,
    LED_SEAGREEN,
    LED_CRIMSON,
    LED_LAVENDER,
    LED_INDIGO,
    LED_DARKORANGE,
    LED_CHOCOLATE,
    LED_FIREBRICK,
    LED_CORAL,
    LED_TOMATO
} Led_Single_Status;

Led_Single_Status Led_Status;
void WS28_Single_Color()
{
	switch(Led_Status)
	{
		case LED_OFF:           Effect_CYAN(256, 10); break;
		case LED_WHITE:         Effect_WHITE(256, 10); break;
		case LED_RED:           Effect_RED(256, 10); break;
		case LED_GREEN:         Effect_GREEN(256, 10); break;
		case LED_BLUE:          Effect_BLUE(256, 10); break;
		case LED_CYAN:          Effect_CYAN(256, 10); break;
		case LED_MAGENTA:       Effect_MAGENTA(256, 10); break;
		case LED_YELLOW:        Effect_YELLOW(256, 10); break;
		case LED_ORANGE:        Effect_ORANGE(256, 10); break;
		case LED_PINK:          Effect_PINK(256, 10); break;
		case LED_PURPLE:        Effect_PURPLE(256, 10); break;
		case LED_TEAL:          Effect_TEAL(256, 10); break;
		case LED_LIME:          Effect_LIME(256, 10); break;
		case LED_AQUA:          Effect_AQUA(256, 10); break;
		case LED_MAROON:        Effect_MAROON(256, 10); break;
		case LED_NAVY:          Effect_NAVY(256, 10); break;
		case LED_OLIVE:         Effect_OLIVE(256, 10); break;
		case LED_SILVER:        Effect_SILVER(256, 10); break;
		case LED_GRAY:          Effect_GRAY(256, 10); break;
		case LED_SKYBLUE:       Effect_SKYBLUE(256, 10); break;
		case LED_VIOLET:        Effect_VIOLET(256, 10); break;
		case LED_BROWN:         Effect_BROWN(256, 10); break;
		case LED_GOLD:          Effect_GOLD(256, 10); break;
		case LED_TAN:           Effect_TAN(256, 10); break;
		case LED_FORESTGREEN:   Effect_FORESTGREEN(256, 10); break;
		case LED_SEAGREEN:      Effect_SEAGREEN(256, 10); break;
		case LED_CRIMSON:       Effect_CRIMSON(256, 10); break;
		case LED_LAVENDER:      Effect_LAVENDER(256, 10); break;
		case LED_INDIGO:        Effect_INDIGO(256, 10); break;
		case LED_DARKORANGE:    Effect_DARKORANGE(256, 10); break;
		case LED_CHOCOLATE:     Effect_CHOCOLATE(256, 10); break;
		case LED_FIREBRICK:     Effect_FIREBRICK(256, 10); break;
		case LED_CORAL:         Effect_CORAL(256, 10); break;
		case LED_TOMATO:        Effect_TOMATO(256, 10); break;
		default:                Effect_BLACK(256, 10); break;
	}
}
//======================RainBow_Effects====================================================//
//======================Function Handle RB==================================================//
//==========================Hue===============================================================//
void HSVtoRGB(float h, float s, float v, uint8_t* r, uint8_t* g, uint8_t* b) {
    float c = v * s;
    float x = c * (1 - fabs(fmod(h / 60.0, 2) - 1));
    float m = v - c;
    float r1, g1, b1;

    if (h < 60) { r1 = c; g1 = x; b1 = 0; }
    else if (h < 120) { r1 = x; g1 = c; b1 = 0; }
    else if (h < 180) { r1 = 0; g1 = c; b1 = x; }
    else if (h < 240) { r1 = 0; g1 = x; b1 = c; }
    else if (h < 300) { r1 = x; g1 = 0; b1 = c; }
    else { r1 = c; g1 = 0; b1 = x; }

    *r = (r1 + m) * 255;
    *g = (g1 + m) * 255;
    *b = (b1 + m) * 255;
}
uint8_t clamp(float val) {
    if (val < 0.0f) return 0;
    if (val > 255.0f) return 255;
    return (uint8_t)(val + 0.5f);
}
uint16_t XY_to_Index(uint8_t x, uint8_t y) {
    if (y % 2 == 0)	{return y * 16 + x;}
    else	{return y * 16 + (15 - x);}
}
//==================Handle Fade====================================================///
uint16_t FadeStep = 0;
uint8_t Fade_Rainbow() {
    const uint16_t totalSteps = 360;
    float hue = ((float)FadeStep / totalSteps) * 360.0;

    uint8_t r, g, b;
    HSVtoRGB(hue, 1.0, 1.0, &r, &g, &b);
    for(uint16_t i = 0; i < 256; i++) {
        Set_LED(i, r, g, b);
    }

    FadeStep+=9;
    if(FadeStep >= totalSteps) {
    	FadeStep = 0;
        return 0x03;
    }
    return 0x01;
}
//===============Handle RainBowCenterOut==============================================================//
uint16_t RB_COStep = 0;
uint8_t RB_CenterOut() {
    const float centerX = 7.5;
    const float centerY = 7.5;
    const uint16_t totalSteps = 360;
    float global_hue = ((float)RB_COStep / totalSteps) * 360.0;

    for (uint8_t y = 0; y < 16; y++) {
        for (uint8_t x = 0; x < 16; x++) {
            float dx = x - centerX;
            float dy = y - centerY;
            float dist = sqrt(dx*dx + dy*dy);

            float local_hue = fmod(global_hue + dist * 20.0, 360.0);

            uint8_t r, g, b;
            HSVtoRGB(local_hue, 1.0, 1.0, &r, &g, &b);

            uint16_t index = XY_to_Index(x, y);
            Set_LED(index, r, g, b);
        }
    }
    RB_COStep+=10;
    if (RB_COStep >= totalSteps) {
    	RB_COStep = 0;
        return 0x03;
    }
    return 0x01;
}
//=================Handle Rainbow1=================================================================//
uint16_t RB1Step = 0;
uint8_t RB1() {
    float factor1, factor2;
    uint16_t ind;
    for(uint16_t j = 0; j < 256; j++) {
    	ind = (RB1Step + j) % 255;
        uint8_t segment = ind / 85;

        float pos = (float)(ind % 85) / 85.0f;
        factor1 = 1.0f - pos;
        factor2 = pos;

        uint8_t r = 0, g = 0, b = 0;
        switch(segment) {
        case 0:		r = clamp(255 * factor1 + 0 * factor2);
            		g = clamp(165 * factor1 + 255 * factor2);
            		b = 0; break;
        case 1:     r = clamp(0 * factor1 + 255 * factor2);
        			g = clamp(255 * factor1 + 0 * factor2);
        			b = clamp(0 * factor1 + 255 * factor2); break;
        case 2:
        default:	r = 255;
        			g = clamp(0 * factor1 + 165 * factor2);
        			b = clamp(255 * factor1 + 0 * factor2); break;
        }
        Set_LED(j, r, g, b);
    }
    if(RB1Step >= 256) { RB1Step = 0; return 0x03; }
    else RB1Step += 9;
    return 0x01;
}
//=======================Handle WAVE1==============================================================//
uint16_t Wave1Step = 0;

uint8_t Wave1() {
    float factor1, factor2;
    uint16_t ind;

    for (uint16_t j = 0; j < 256; j++) {

        float wave = (sinf((j + Wave1Step) * 0.1f) + 1.0f) * 0.5f;  // 0.0 → 1.0
        ind = (uint16_t)(wave * (256 - 1)) % 256;

        uint8_t segment = ind / 85;
        float pos = (float)(ind % 85) / 85.0f;
        factor1 = 1.0f - pos;
        factor2 = pos;

        uint8_t r = 0, g = 0, b = 0;

        switch(segment) {
            case 0: 	r = clamp(255 * factor1 + 0 * factor2);
                		g = clamp(165 * factor1 + 255 * factor2);
                		b = 0; break;
            case 1:    	r = clamp(0 * factor1 + 255 * factor2);
                		g = clamp(255 * factor1 + 0 * factor2);
                		b = clamp(0 * factor1 + 255 * factor2); break;
            case 2:
            default:	r = 255;
                 	 	g = clamp(0 * factor1 + 165 * factor2);
                 	 	b = clamp(255 * factor1 + 0 * factor2); break;
        }
        Set_LED(j, r, g, b);
    }
    Wave1Step += 3;
    if (Wave1Step >= 1000) Wave1Step = 0;
    return 0x01;
}

//=======================Handle RainBow2==============================================================//
uint16_t RB2Step = 0;
uint8_t RB2() {
    float factor1, factor2;
    uint16_t ind;

    for (uint16_t j = 0; j < 256; j++) {
        ind = (RB2Step + j) % 255;
        uint8_t segment = ind / 85;  // 0, 1, 2
        float pos = (float)(ind % 85) / 85.0f;

        factor1 = 1.0f - pos;
        factor2 = pos;

        uint8_t r = 0, g = 0, b = 0;

        switch (segment) {
        case 0:  	r = clamp(255 * factor1);
            		g = clamp(255 * factor2);
            		b = 0; break;

        case 1:		r = 0;
        			g = clamp(255 * factor1);
        			b = clamp(255 * factor2); break;

        case 2:
        default:	r = clamp(255 * factor2);
            		g = 0;
            		b = clamp(255 * factor1); break;
        }
        Set_LED(j, r, g, b);
    }

    if(RB2Step >= 256) { RB2Step = 0; return 0x03; }
     else RB2Step += 9;
        return 0x01;
}
//=================================================Handle WAVE2==============================================================//
uint16_t Wave2Step = 0;
uint8_t Wave2() {
    float factor1, factor2;
    uint16_t ind;

    for (uint16_t j = 0; j < 256; j++) {
        float wave = (sinf((j + Wave2Step) * 0.1f) + 1.0f) * 0.5f;  // 0.0 → 1.0
        ind = (uint16_t)(wave * (256 - 1)) % 256;

        uint8_t segment = ind / 85;
        float pos = (float)(ind % 85) / 85.0f;
        factor1 = 1.0f - pos;
        factor2 = pos;
        uint8_t r = 0, g = 0, b = 0;

        switch(segment) {
            case 0:   	r = clamp(255 * factor1 + 0 * factor2);
                		g = clamp(0 * factor1 + 255 * factor2);
                		b = 0; break;

            case 1:		r = 0;
                		g = clamp(255 * factor1 + 0 * factor2);
                		b = clamp(0 * factor1 + 255 * factor2); break;

            case 2:
            default:	r = clamp(0 * factor1 + 255 * factor2);
                		g = 0;
                		b = clamp(255 * factor1 + 0 * factor2); break;
        }
        Set_LED(j, r, g, b);
    }
    Wave2Step += 3;
    if (Wave2Step >= 1000) Wave2Step = 0;
    return 0x01;
}

//===================RainBowBlock===================================//
#define NUM_LEDS 256
#define BLOCK_SIZE 16
#define NUM_BLOCKS (NUM_LEDS / BLOCK_SIZE)

typedef struct {
    uint8_t r, g, b;
} Color;

Color led_buffer[NUM_LEDS];
uint8_t block_index = 0;
int8_t direction = 1;
float h = 0;

void Fade_LED_Buffer(float fade_factor) {
    for (int i = 0; i < NUM_LEDS; i++) {
        led_buffer[i].r *= fade_factor;
        led_buffer[i].g *= fade_factor;
        led_buffer[i].b *= fade_factor;
    }
}

void Apply_LED_Buffer() {
    for (int i = 0; i < NUM_LEDS; i++) {
        Set_LED(i, led_buffer[i].r, led_buffer[i].g, led_buffer[i].b);
    }
    Set_Brightness(10);
    WS2812_Send();
}

void RainbowBlocks() {
    float fade_factor = 0.85f;

    uint8_t r, g, b;
    HSVtoRGB(h, 1.0, 1.0, &r, &g, &b);
    h += 360.0f / NUM_BLOCKS;
    if (h >= 360.0f) h -= 360.0f;

    Fade_LED_Buffer(fade_factor);

    for (int i = 0; i < BLOCK_SIZE; i++) {
        int led_id = block_index * BLOCK_SIZE + i;
        if (led_id < NUM_LEDS) {
            led_buffer[led_id].r = r;
            led_buffer[led_id].g = g;
            led_buffer[led_id].b = b;
        }
    }

    Apply_LED_Buffer();

    block_index += direction;
    if (block_index == NUM_BLOCKS - 1 || block_index == 0) {
        direction *= -1;
    }
}
//============Call Effects RainBow===================================================================//
void Effect_FADE(int brightness){
	Fade_Rainbow();
	Set_Brightness(brightness);
   	WS2812_Send();
}
void Effect_RainBow1(int brightness)
{
    RB1();
    Set_Brightness(brightness);
    WS2812_Send();
}
void Effect_Wave1(int brightness)
{
    Wave1();
    Set_Brightness(brightness);
    WS2812_Send();
}
void Effect_RainBow2(int brightness)
{
	RB2();
	Set_Brightness(brightness);
	WS2812_Send();
}
void Effect_Wave2(int brightness)
{
	Wave2();
	Set_Brightness(brightness);
	WS2812_Send();
}
void Effect_RainBow_Center(int brightness)
{
	RB_CenterOut();
	Set_Brightness(brightness);
	WS2812_Send();
}

//=======================HANDLE ==================================================//
typedef enum {
    WS_EFFECT_NONE = 0,
    WS_EFFECT_FADE,
    WS_EFFECT_RB1,
    WS_EFFECT_WAVE1,
    WS_EFFECT_RB2,
    WS_EFFECT_WAVE2,
    WS_EFFECT_CENTER,
    WS_EFFECT_BLOCK
} WS_EffectMode;

WS_EffectMode CurrentEffect;
void WS28_Run_Effect()
{
    switch(CurrentEffect)
    {
        case WS_EFFECT_NONE: Effect_BLACK(256, 10); break;

        case WS_EFFECT_FADE: Effect_FADE(10); break;

        case WS_EFFECT_RB1: Effect_RainBow1(10); break;

        case WS_EFFECT_WAVE1: Effect_Wave1(10); break;

        case WS_EFFECT_RB2: Effect_RainBow2(10); break;

        case WS_EFFECT_WAVE2: Effect_Wave2(10); break;

        case WS_EFFECT_CENTER: Effect_RainBow_Center(10);  break;

        case WS_EFFECT_BLOCK: RainbowBlocks(); break;
    }
}
//======================Handle Music==============================//
int32_t read_audio_amp(ADC_HandleTypeDef *hadc)
{
    uint32_t total = 0;
    for (int i = 0; i < 144; i++) {
        HAL_ADC_Start(hadc);
        HAL_ADC_PollForConversion(hadc, HAL_MAX_DELAY);
        uint16_t val = HAL_ADC_GetValue(hadc);
        int32_t delta = val - 2048;
        total += (delta < 0) ? -delta : delta;
        HAL_ADC_Stop(hadc); // Optional
    }
    return total / 144;
}

#define NUM_BANDS      16
#define MAX_HEIGHT     16

int column_heights[NUM_BANDS] = {0};

void Effect_PseudoSpectrumSmooth() {
    for (int x = 0; x < NUM_BANDS; x++) {

        uint32_t amp = read_audio_amp(&hadc1);
        if (amp > 1500) amp = 1500;
        int target_height = (amp * MAX_HEIGHT) / 1500;


        if (target_height > column_heights[x]) {
            column_heights[x] = target_height;
        } else if (column_heights[x] > 0) {
            column_heights[x] -= 2;
        }


        for (int y = 0; y < MAX_HEIGHT; y++) {
            uint16_t idx = XY_to_Index(x, 15 - y);

            if (y < column_heights[x]) {
                float hue = (float)x / NUM_BANDS * 360.0f;
                uint8_t r, g, b;
                HSVtoRGB(hue, 1.0f, 1.0f, &r, &g, &b);
                Set_LED(idx, r, g, b);
            } else {
                Set_LED(idx, 0, 0, 0);
            }
        }
    }

    Set_Brightness(25);
    WS2812_Send();
}
//====================Handled Button========================///
Button_TypeDef UserButton;
Button_TypeDef Button1;
Button_TypeDef Button2;
Button_TypeDef Button3;


volatile uint8_t updateEffect = 0;
volatile uint8_t updateSingleColor = 0;
volatile uint8_t isAudioEffectOn = 0;
volatile uint8_t isLedOn = 1;
WS_EffectMode previousEffect;
Led_Single_Status previousColor;
uint8_t previousAudioEffect = 0;


void btn_press_short_callback(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
    if ((GPIOx != GPIOA || GPIO_Pin != GPIO_PIN_0) && !isLedOn){
        return;
    }

    if ((GPIOx == GPIOA) && (GPIO_Pin == GPIO_PIN_0))
    {
        if (isLedOn)
        {
            isLedOn = 0;
            previousEffect = CurrentEffect;
            previousColor = Led_Status;
            previousAudioEffect = isAudioEffectOn;

            Off_LED();
            isAudioEffectOn = 0;
            CurrentEffect = WS_EFFECT_NONE;
            Led_Status = LED_OFF;
        }
        else
        {
            isLedOn = 1;
            isAudioEffectOn = previousAudioEffect;
            CurrentEffect = previousEffect;
            Led_Status = previousColor;

            if (CurrentEffect == WS_EFFECT_NONE)
                updateSingleColor = 1;
            else
                updateEffect = 1;
        }
        return;
    }

    if ((GPIOx == GPIOC) && (GPIO_Pin == GPIO_PIN_6))
    {
        isAudioEffectOn = 0;
        Led_Status++;
        if (Led_Status > LED_TOMATO)
        {
            Led_Status = LED_OFF;
        }

        CurrentEffect = WS_EFFECT_NONE;
        updateSingleColor = 1;
    }

    if ((GPIOx == GPIOC) && (GPIO_Pin == GPIO_PIN_8))
    {
        isAudioEffectOn = 0;

        if (CurrentEffect < WS_EFFECT_BLOCK)
        {
            CurrentEffect++;
        }
        else
        {
            CurrentEffect = WS_EFFECT_FADE;
        }

        updateEffect = 1;
    }

    if ((GPIOx == GPIOC) && (GPIO_Pin == GPIO_PIN_9))
    {
        if (!isAudioEffectOn) {
            isAudioEffectOn = 1;
            CurrentEffect = WS_EFFECT_NONE;
        } else {
            isAudioEffectOn = 0;
            updateEffect = 1;
        }
    }
}


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_I2C1_Init();
  MX_I2S3_Init();
  MX_SPI1_Init();
  MX_TIM1_Init();
  MX_USB_HOST_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */

  button_init(&UserButton, GPIOA, GPIO_PIN_0);
  button_init(&Button1, GPIOC, GPIO_PIN_6);
  button_init(&Button2, GPIOC, GPIO_PIN_8);
  button_init(&Button3, GPIOC, GPIO_PIN_9);
  Led_Status = LED_OFF;
  CurrentEffect = WS_EFFECT_NONE;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
    MX_USB_HOST_Process();

    /* USER CODE BEGIN 3 */
    button_handle(&UserButton);
    button_handle(&Button1);
    button_handle(&Button2);
    button_handle(&Button3);

    if (!isLedOn) {
        continue;
    }
    if (isAudioEffectOn) {
    	Effect_PseudoSpectrumSmooth();
    }
    else if (updateSingleColor) {
        updateSingleColor = 0;
        CurrentEffect = WS_EFFECT_NONE;
        WS28_Single_Color();
    }
    else if (updateEffect) {
        updateEffect = 0;
        WS28_Run_Effect();
    }
    else {
        if (CurrentEffect == WS_EFFECT_NONE)
            WS28_Single_Color();
        else
            WS28_Run_Effect();
    }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 72;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 3;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
