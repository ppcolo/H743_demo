/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2021-08-04     bkk          first version
 */

#include <rtthread.h>
#include <rtdevice.h>
#include <board.h>
#include <string.h>
#include <stdio.h>

#include "ltdc.h"
#include "gt9xxx.h"
#include "sdram_fmc_drv.h"
#include "touch_test.h"
//#include "lv_demo.h"

int main(void)
{
	SCB_EnableICache();
	SCB_EnableDCache();

	HAL_Init();

	SCB->CACR |= 1 << 2; /* 强制 D-Cache 透写,如不开启透写,实际使用中可能遇到各种问题 */

	SystemClock_Config();
	MX_GPIO_Init();
	MX_USART1_UART_Init();
	MX_FMC_Init();
	MX_DMA2D_Init();
	MX_LTDC_Init();
	gt9xxx_init();
	ltdc_init();
	// SDRAM_Init();
	sdram_test();

	gt911_sample();

	rt_pin_mode(GET_PIN(A, 7), PIN_MODE_OUTPUT);//LED背光
    rt_pin_write(GET_PIN(A, 7), PIN_HIGH);

    rt_pin_mode(GET_PIN(C, 4), PIN_MODE_OUTPUT);//LCD Power
    rt_pin_write(GET_PIN(C, 4), PIN_HIGH);

    rt_pin_mode(GET_PIN(E, 2), PIN_MODE_OUTPUT);//LED指示灯
	rt_pin_write(GET_PIN(E, 2), PIN_HIGH);

	uint16_t pix_color = 0;
    ltdc_draw_point(151, 151, 0x01F0);
    pix_color = ltdc_read_point(151, 151);
    printf("pix_color:%#x \r\n",pix_color);

	dma2d_fill(0, 0, 200, 200, 0x1111);
	rt_thread_mdelay(5000);
	dma2d_fill(300, 300, 1023, 599, 0x5555);
	rt_thread_mdelay(5000);

//	lvgl_disp_sample();

	while (1)
	{

		ltdc_clear(0xf100);
		rt_pin_write(GET_PIN(E, 2), PIN_LOW);
		rt_thread_mdelay(5000);

		ltdc_clear(0x0f10);
		rt_pin_write(GET_PIN(E, 2), PIN_HIGH);
		rt_thread_mdelay(5000);

	}

  /* USER CODE END 3 */
}
