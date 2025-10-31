#include <stdio.h>
#include <rtdevice.h>
#include <board.h>

#include "string.h"
#include "ctiic.h"
#include "gt9xxx.h"

/* 定义触摸点地址 */

TouchStructure TouchInfo = {
    0,
    0,
    0,
    0,
    0,
};

const uint16_t TPX[] = {0x8150, 0x8158, 0x8160, 0x8168, 0x8170};
/* 定义触摸点的颜色 */
//const uint16_t POINT_COLOR_TBL[TOUCH_MAX] = {RED, GREEN, BLUE, GRAY, WHITE};

/* 注意: 除了GT9271支持10点触摸之外, 其他触摸芯片只支持 5点触摸 */
uint8_t g_gt_tnum = 5;      /* 默认支持的触摸屏点数(5点触摸) */

/**
 * @brief       向gt9xxx写入一次数据
 * @param       reg : 起始寄存器地址
 * @param       buf : 数据缓缓存区
 * @param       len : 写数据长度
 * @retval      0, 成功; 1, 失败;
 */
static uint8_t gt9xxx_wr_reg(uint16_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;
    uint8_t ret = 0;
    ct_iic_start();
    ct_iic_send_byte(GT9XXX_CMD_WR);    /* 发送写命令 */
    ct_iic_wait_ack();
    ct_iic_send_byte(reg >> 8);         /* 发送高8位地址 */
    ct_iic_wait_ack();
    ct_iic_send_byte(reg & 0XFF);       /* 发送低8位地址 */
    ct_iic_wait_ack();

    for (i = 0; i < len; i++)
    {
        ct_iic_send_byte(buf[i]); /* 发数据 */
        ret = ct_iic_wait_ack();

        if (ret)break;
    }

    ct_iic_stop(); /* 产生一个停止条件 */
    return ret;
}

/**
 * @brief       从gt9xxx读出一次数据
 * @param       reg : 起始寄存器地址
 * @param       buf : 数据缓缓存区
 * @param       len : 读数据长度
 * @retval      无
 */
//static void gt9xxx_rd_reg(uint16_t reg, uint8_t *buf, uint8_t len)
//{
//    uint8_t i;
//    ct_iic_start();
//    ct_iic_send_byte(GT9XXX_CMD_WR);                        /* 发送写命令 */
//    ct_iic_wait_ack();
//    ct_iic_send_byte(reg >> 8);                             /* 发送高8位地址 */
//    ct_iic_wait_ack();
//    ct_iic_send_byte(reg & 0XFF);                           /* 发送低8位地址 */
//    ct_iic_wait_ack();
//    ct_iic_start();
//    ct_iic_send_byte(GT9XXX_CMD_RD);                        /* 发送读命令 */
//    ct_iic_wait_ack();

//    for (i = 0; i < len; i++)
//    {
//        buf[i] = ct_iic_read_byte(i == (len - 1) ? 0 : 1);  /* 发数据 */
//    }

//    ct_iic_stop();                                          /* 产生一个停止条件 */
//}


uint8_t gt9xx_WR_DATA(uint16_t addr, uint8_t data)
{
    uint8_t reg;
    ct_iic_start();
    ct_iic_send_byte(GT9XXX_CMD_WR);
    ct_iic_wait_ack();
    ct_iic_send_byte((uint8_t)(addr >> 8));
    ct_iic_wait_ack();
    ct_iic_send_byte((uint8_t)addr);
    ct_iic_wait_ack();
    ct_iic_send_byte(data);
    ct_iic_wait_ack();
    ct_iic_stop();
    reg = 1;
    return reg;
}


uint8_t gt9xx_RD_DATA(uint16_t addr, uint8_t len, uint8_t *value)
{
    uint8_t reg = 0, i;
    ct_iic_start();
    ct_iic_send_byte(GT9XXX_CMD_WR); // 发送写指令
    ct_iic_wait_ack();
    ct_iic_send_byte((uint8_t)(addr >> 8));
    ct_iic_wait_ack();
    ct_iic_send_byte((uint8_t)addr);
    ct_iic_wait_ack();
    ct_iic_start();
    ct_iic_send_byte(GT9XXX_CMD_RD);
    ct_iic_wait_ack();
    for (i = 0; i < len; i++)
    {
        if (i == (len - 1))
        {
            value[i] = ct_iic_read_byte(0x00);
        }
        else
        {
            value[i] = ct_iic_read_byte(0x01);
        }
    }
    ct_iic_stop();
    reg = 1;
    return reg;
}


void GT_INTScan(void)
{
    uint8_t touchData[2 + 8 * TOUCH_MAX]; // 用于存储触摸数据
    uint8_t i = 0;
    gt9xx_RD_DATA(0x814E, 2 + 8 * TOUCH_MAX, touchData); // 读数据
    gt9xx_WR_DATA(0x814E, 0);                            // 清除触摸芯片的寄存器标志位
    TouchInfo.num = touchData[0] & 0x0f;                 // 取当前的触摸点数

    if ((TouchInfo.num >= 1) && (TouchInfo.num <= 5)) //  当触摸数在 1-5 之间时
    {
        for (i = 0; i < TouchInfo.num; i++) // 取相应的触摸坐标
        {

                TouchInfo.x[i] = (touchData[3 + 8 * i] << 8) | touchData[2 + 8 * i]; // 获取X坐标
                TouchInfo.y[i] = (touchData[5 + 8 * i] << 8) | touchData[4 + 8 * i]; // 获取Y坐标

           printf("x[%d]:%d,y[%d]:%d\r\n", i, TouchInfo.x[i], i, TouchInfo.y[i]);

		}
        TouchInfo.flag = 1; // 触摸标志位置1，代表有触摸动作发生

	}

	else
	{
		TouchInfo.flag = 0; // 触摸标志位置0，无触摸动作
	}


}


void gt9xxx_init(void) {
    GPIO_InitTypeDef gpio_init_struct;

    GT9XXX_RST_GPIO_CLK_ENABLE(); /* RST引脚时钟使能 */
    GT9XXX_INT_GPIO_CLK_ENABLE(); /* INT引脚时钟使能 */

    gpio_init_struct.Pin = GT9XXX_RST_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP; /* 推挽输出 */
    gpio_init_struct.Pull = GPIO_PULLUP; /* 上拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_VERY_HIGH; /* 高速 */
    HAL_GPIO_Init(GT9XXX_RST_GPIO_PORT, &gpio_init_struct); /* 初始化RST引脚 */

    gpio_init_struct.Pin = GT9XXX_INT_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_INPUT; /* 输入 */
    gpio_init_struct.Pull = GPIO_PULLUP; /* 上拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_VERY_HIGH; /* 高速 */
    HAL_GPIO_Init(GT9XXX_INT_GPIO_PORT, &gpio_init_struct); /* 初始化INT引脚 */
    HAL_GPIO_WritePin(GT9XXX_INT_GPIO_PORT, GT9XXX_INT_GPIO_PIN, GPIO_PIN_RESET);

    ct_iic_init(); /* 初始化电容屏的I2C总线 */
    GT9XXX_RST(0); /* 复位 */
    rt_thread_mdelay(10);
    GT9XXX_RST(1); /* 释放复位 */
    rt_thread_mdelay(15);

    uint8_t gt9xx_Info[11] = {0};
    uint8_t gt9xx_Version = 0;

    gt9xx_RD_DATA(GT_ID_Addr, 11, gt9xx_Info);
    gt9xx_RD_DATA(GT_CFG_Addr, 1, &gt9xx_Version);
    if (gt9xx_Info[0] == '9') // 判断第一个字符是否为 9
    {
        printf("Touch ID: GT%.4s \r\n", gt9xx_Info); // 打印触摸芯片的ID
        printf("Firmware Version: 0X%.4x\r\n", (gt9xx_Info[5] << 8) + gt9xx_Info[4]); // 芯片固件版本
        printf("Touch Resolution: %d * %d\r\n", (gt9xx_Info[7] << 8) + gt9xx_Info[6],
               (gt9xx_Info[9] << 8) + gt9xx_Info[8]); // 当前触摸分辨率
        printf("Touch Parameter Configuration Version: 0X%.2x \r\n", gt9xx_Version); // 触摸配置版本
    } else {
        printf("Touch Error\r\n"); // 错误，未检测到触摸屏
    }

    uint8_t temp[5];
    temp[0] = 0X02;
    gt9xxx_wr_reg(GT9XXX_CTRL_REG, temp, 1); /* 软复位GT9XXX */

    rt_thread_mdelay(10);

    temp[0] = 0X00;
    gt9xxx_wr_reg(GT9XXX_CTRL_REG, temp, 1); /* 结束复位, 进入读坐标状态 */

    rt_thread_mdelay(15);
}

