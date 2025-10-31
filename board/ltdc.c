
#include "ltdc.h"
#include "board.h"

_ltdc_dev lcdltdc;  /* 管理LCD LTDC的重要参数 */

#define FRAMEBUF_BASE_ADDR 0xC0000000
uint16_t (*framebuf)[600] = (uint16_t (*)[600])FRAMEBUF_BASE_ADDR;

void ltdc_switch(uint8_t sw)
{
    if (sw == 1)
    {
        __HAL_LTDC_ENABLE(&hltdc);
    }
    else if (sw == 0)
    {
        __HAL_LTDC_DISABLE(&hltdc);
    }
}


void ltdc_layer_switch(uint8_t layerx, uint8_t sw)
{
    if (sw == 1)
    {
        __HAL_LTDC_LAYER_ENABLE(&hltdc, layerx);
    }
    else if (sw == 0)
    {
        __HAL_LTDC_LAYER_DISABLE(&hltdc, layerx);
    }

    __HAL_LTDC_RELOAD_CONFIG(&hltdc);
}


void ltdc_select_layer(uint8_t layerx)
{
    lcdltdc.activelayer = layerx;
}


void ltdc_display_dir(uint8_t dir)
{
    lcdltdc.dir = dir;    /* 显示方向 */

    if (dir == 0)         /* 竖屏 */
    {
        lcdltdc.width = lcdltdc.pheight;
        lcdltdc.height = lcdltdc.pwidth;
    }
    else if (dir == 1)    /* 横屏 */
    {
        lcdltdc.width = lcdltdc.pwidth;
        lcdltdc.height = lcdltdc.pheight;
    }
}


void dma2d_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t color)
{
    uint32_t addr;
    uint32_t offline = 0;

    uint32_t psx, psy, pex, pey;   /* 以LCD面板为基准的坐标系,不随横竖屏变化而变化 */

    /* 坐标系转换 */
    if (lcdltdc.dir)               /* 横屏 */
    {
        psx = sx;
        psy = sy;
        pex = ex;
        pey = ey;
    }
    else                          /* 竖屏 */
    {
        psx = sy;
        psy = lcdltdc.pheight - ex - 1;
        pex = ey;
        pey = lcdltdc.pheight - sx - 1;
    }

    /* 横屏 */
    addr = (uint32_t)framebuf + lcdltdc.pixsize * (lcdltdc.pwidth * psy + psx);
    offline = lcdltdc.pwidth - (pex - psx + 1);

    /* 使能DMA2D时钟并停止DMA2D */
    __HAL_RCC_DMA2D_CLK_ENABLE();
    DMA2D->CR &= ~DMA2D_CR_START;

    /* 设置DMA2D工作模式 */
    DMA2D->CR = DMA2D_R2M;  /* 寄存器到存储器 */

    /* 设置DMA2D的相关参数 */
    /* 颜色格式设置(OPFCCR) */
    DMA2D->OPFCCR = LTDC_PIXEL_FORMAT_RGB565;

    /* 输出存储器地址(OMAR) */
    DMA2D->OMAR = addr;

    /* 输出窗口(OOR NLR) */
    DMA2D->OOR = offline;
    DMA2D->NLR = ((pex - psx + 1) << 16) | (pey - psy + 1); /* 像素数 */

    /* 颜色寄存器(仅R2M时设置) OCOLR */
    DMA2D->OCOLR = color;

    /* 启动DMA2D传输 */
    DMA2D->CR |= DMA2D_CR_START;    /* 启动DMA2D */

    /* 等待DMA2D传输完成，清除相关标志 */
    while((DMA2D->ISR & DMA2D_FLAG_TC) == 0);
    DMA2D->IFCR |= DMA2D_FLAG_TC;
}


/**
 * @brief       在指定区域内填充指定颜色块,DMA2D填充
 * @note        此函数仅支持uint16_t,RGB565格式的颜色数组填充.
 *              (sx,sy),(ex,ey):填充矩形对角坐标,区域大小为:(ex - sx + 1) * (ey - sy + 1)
 *              注意:sx,ex,不能大于lcddev.width - 1; sy,ey,不能大于lcddev.height - 1
 * @param       sx,sy       : 起始坐标
 * @param       ex,ey       : 结束坐标
 * @param       color       : 填充的颜色数组首地址
 * @retval      无
 */
void ltdc_color_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *color)
{
    uint32_t psx, psy, pex, pey;   /* 以LCD面板为基准的坐标系,不随横竖屏变化而变化 */
    uint32_t timeout = 0;
    uint16_t offline;
    uint32_t addr;

    /* 坐标系转换 */
    if (lcdltdc.dir)               /* 横屏 */
    {
        psx = sx;
        psy = sy;
        pex = ex;
        pey = ey;
    }
    else                          /* 竖屏 */
    {
        psx = sy;
        psy = lcdltdc.pheight - ex - 1;
        pex = ey;
        pey = lcdltdc.pheight - sx - 1;
    }

    offline = lcdltdc.pwidth - (pex - psx + 1);
    addr = ((uint32_t)framebuf[lcdltdc.activelayer] + lcdltdc.pixsize * (lcdltdc.pwidth * psy + psx));

    RCC->AHB1ENR |= 1 << 23;            /* 使能DM2D时钟 */

    DMA2D->CR = 0 << 16;                /* 存储器到存储器模式 */
    DMA2D->FGPFCCR = LTDC_PIXEL_FORMAT_RGB565;    /* 设置颜色格式 */
    DMA2D->FGOR = 0;                    /* 前景层行偏移为0 */
    DMA2D->OOR = offline;               /* 设置行偏移 */
    DMA2D->CR &= ~(1 << 0);             /* 先停止DMA2D */
    DMA2D->FGMAR = (uint32_t)color;     /* 源地址 */
    DMA2D->OMAR = addr;                 /* 输出存储器地址 */
    DMA2D->NLR = (pey - psy + 1) | ((pex - psx + 1) << 16); /* 设定行数寄存器 */
    DMA2D->CR |= 1 << 0;                /* 启动DMA2D */

    while ((DMA2D->ISR & (1 << 1)) == 0)/* 等待传输完成 */
    {
        timeout++;

        if (timeout > 0X1FFFFF)break;   /* 超时退出 */
    }

    DMA2D->IFCR |= 1 << 1;              /* 清除传输完成标志 */
}


void dma2d_fill_color(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t *color)
{
    uint32_t addr;
    uint32_t offline = 0;

    uint32_t psx, psy, pex, pey;   /* 以LCD面板为基准的坐标系,不随横竖屏变化而变化 */

    /* 坐标系转换 */
    if (lcdltdc.dir)               /* 横屏 */
    {
        psx = sx;
        psy = sy;
        pex = ex;
        pey = ey;
    }
    else                          /* 竖屏 */
    {
        psx = sy;
        psy = lcdltdc.pheight - ex - 1;
        pex = ey;
        pey = lcdltdc.pheight - sx - 1;
    }

    /* 横屏 */
    addr = (uint32_t)framebuf + lcdltdc.pixsize * (lcdltdc.pwidth * psy + psx);
    offline = lcdltdc.pwidth - (pex - psx + 1);

    /* 使能DMA2D时钟并停止DMA2D */
    __HAL_RCC_DMA2D_CLK_ENABLE();
    DMA2D->CR &= ~DMA2D_CR_START;

    /* 设置DMA2D工作模式 */
    DMA2D->CR = DMA2D_M2M;  /* 存储器到存储器 */

    /* 设置DMA2D的相关参数 */
    /* 颜色格式设置(FGPFCCR) */
    DMA2D->FGPFCCR = LTDC_PIXEL_FORMAT_RGB565;

    /* 输入 & 输出存储器地址(FGMAR & OMAR) */
    DMA2D->FGMAR = (uint32_t)color;
    DMA2D->OMAR = addr;

    /* 输出窗口(FGOR OOR NLR) */
    DMA2D->FGOR = 0;
    DMA2D->OOR = offline;
    DMA2D->NLR = ((pex - psx + 1) << 16) | (pey - psy + 1); /* 像素数 */

    /* 启动DMA2D传输 */
    DMA2D->CR |= DMA2D_CR_START;    /* 启动DMA2D */

    /* 等待DMA2D传输完成，清除相关标志 */
    while((DMA2D->ISR & DMA2D_FLAG_TC) == 0);
    DMA2D->IFCR |= DMA2D_FLAG_TC;
}



void ltdc_draw_point(uint16_t x, uint16_t y, uint32_t color)
{
    if (lcdltdc.dir)
    {   /* 横屏 */
        *(uint16_t *)((uint32_t)framebuf + lcdltdc.pixsize * (lcdltdc.pwidth * y + x)) = color;
    }
    else
    {   /* 竖屏 */
        *(uint16_t *)((uint32_t)framebuf + lcdltdc.pixsize * (lcdltdc.pwidth * (lcdltdc.pheight - x - 1) + y)) = color;
    }
}

uint32_t ltdc_read_point(uint16_t x, uint16_t y)
{
    if (lcdltdc.dir)
    {   /* 横屏 */
        return *(uint16_t *)((uint32_t)framebuf + lcdltdc.pixsize * (lcdltdc.pwidth * y + x)) ;
    }
    else
    {  /* 竖屏 */
        return *(uint16_t *)((uint32_t)framebuf + lcdltdc.pixsize * (lcdltdc.pwidth * (lcdltdc.pheight - x - 1) + y));
    }
}


void ltdc_clear(uint32_t color)
{

    dma2d_fill(0, 0, lcdltdc.width - 1, lcdltdc.height - 1, color);
}


/* 7 1024 600 RGB屏 */
void ltdc_init(void)
{
    /* 裸屏数据写入到lcdltdc */
    lcdltdc.pwidth = 1024; /* LCD面板的宽度 */
    lcdltdc.pheight = 600; /* LCD面板的高度 */
    lcdltdc.width = 1024; /* LCD宽度 */
    lcdltdc.height = 600; /* LCD宽度 */
    lcdltdc.hsw = 20; /* 水平同步宽度 */
    lcdltdc.vsw = 3; /* 垂直同步宽度 */
    lcdltdc.hbp = 140; /* 水平后廊 */
    lcdltdc.vbp = 20; /* 垂直后廊 */
    lcdltdc.hfp = 64; /* 水平前廊 */
    lcdltdc.vfp = 12; /* 垂直前廊  */

    lcdltdc.dir = 1; /* 0,竖屏;1,横屏; */
    lcdltdc.pixsize = 2;/* 每个像素所占字节数 */
   
}

