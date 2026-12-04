
#ifndef __LED_STRIP_DRIVE_H__
#define __LED_STRIP_DRIVE_H__

#include "board_ac632n_demo_cfg.h"
#include "asm/ledc.h"
#include "asm/gpio.h"

// RGB 幻彩灯珠的长度，单位：颗灯珠 
#define LED_STRIP_RGB_LEN 12
// 纯白色灯珠的长度，单位：颗灯珠
#define LED_STRIP_WHITE_LEN 12

// RGB 幻彩灯珠在 ws2812fx 库调用的 起始位置
#define LED_STRIP_RGB_STAR_INDEX 0

// 纯白色灯珠在 ws2812fx 库调用的 起始位置
#define LED_STRIP_WHITE_STAR_INDEX (LED_STRIP_RGB_STAR_INDEX + LED_STRIP_RGB_LEN)

/*
    段结束位置 = 起始位置 + 长度 - 1（setSegment 的 stop 是"绝对像素号"，不是"段内下标"）。
    2026-12-04 修的坑：白光段原来写成 `LED_STRIP_WHITE_LEN - 1`（=11），比 start（12）还小，
    WS2812FX_service() 算出的 _seg_len 恒为 0，导致白光 5~14 档不动、15/16 档
    `copyPixels(..., _seg_len - 1)` 的 -1 变成 65535 而越界。统一用这两个宏，别再手算。
*/
#define LED_STRIP_RGB_STOP_INDEX (LED_STRIP_RGB_STAR_INDEX + LED_STRIP_RGB_LEN - 1)
#define LED_STRIP_WHITE_STOP_INDEX (LED_STRIP_WHITE_STAR_INDEX + LED_STRIP_WHITE_LEN - 1)

#define LED_STRIP_RGB_SEG_INDEX 0
#define LED_STRIP_WHITE_SEG_INDEX 1

#define LEDC_RGB_PIN IO_PORTA_07
#define LEDC_WHITE_PIN IO_PORTA_02

#define _R_PIN IO_PORTB_07
#define _G_PIN IO_PORTA_00
#define _B_PIN IO_PORTA_01
#define _C_PIN IO_PORTA_02 



void led_strip_driver_init(void);
void led_gpio_init(void);
// void led_pwm_init(void);

void fc_rgbw_driver(u8 r, u8 g, u8 b, u8 w);


#endif







