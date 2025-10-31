#ifndef _LTDC_H
#define _LTDC_H

#include <rtthread.h>

typedef struct
{
    uint32_t pwidth;        /* LCD面板的宽度,固定参数,不随显示方向改变,如果为0,说明没有任何RGB屏接入 */
    uint32_t pheight;       /* LCD面板的高度,固定参数,不随显示方向改变 */
    uint16_t hsw;           /* 水平同步宽度 */
    uint16_t vsw;           /* 垂直同步宽度 */
    uint16_t hbp;           /* 水平后廊 */
    uint16_t vbp;           /* 垂直后廊 */
    uint16_t hfp;           /* 水平前廊 */
    uint16_t vfp;           /* 垂直前廊  */
    uint8_t  activelayer;   /* 当前层编号:0/1 */
    uint8_t  dir;           /* 0,竖屏;1,横屏; */
    uint16_t width;         /* LCD宽度 */
    uint16_t height;        /* LCD高度 */
    uint32_t pixsize;       /* 每个像素所占字节数 */
}_ltdc_dev;

/* 函数声明 - 统一使用小写 */
void ltdc_init(void);                    // 改为小写
void ltdc_clear(uint32_t color);
uint32_t ltdc_read_point(uint16_t x, uint16_t y);
void ltdc_draw_point(uint16_t x, uint16_t y, uint32_t color);
void dma2d_fill_color(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t *color);
void ltdc_color_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *color);
void dma2d_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t color);
void ltdc_display_dir(uint8_t dir);
void ltdc_select_layer(uint8_t layerx);
void ltdc_layer_switch(uint8_t layerx, uint8_t sw);
void ltdc_switch(uint8_t sw);

extern _ltdc_dev lcdltdc;               /* 管理LCD LTDC的重要参数 */
extern uint16_t (*framebuf)[600];

#endif

