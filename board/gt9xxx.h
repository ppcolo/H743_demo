#ifndef __GT9XXX_H
#define __GT9XXX_H

#include <rtthread.h>
#include <stm32h7xx.h> 

#define TOUCH_MAX   5


typedef struct
{
    uint8_t flag;
    uint8_t num;
    uint8_t sta;
    uint16_t x[TOUCH_MAX];
    uint16_t y[TOUCH_MAX];
} TouchStructure;

extern TouchStructure TouchInfo;


/******************************************************************************************/
/* GT9XXX INT 和 RST 引脚 定义 */

#define GT9XXX_RST_GPIO_PORT            GPIOB
#define GT9XXX_RST_GPIO_PIN             GPIO_PIN_12
#define GT9XXX_RST_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOB_CLK_ENABLE(); }while(0)       /* PI口时钟使能 */

#define GT9XXX_INT_GPIO_PORT            GPIOD
#define GT9XXX_INT_GPIO_PIN             GPIO_PIN_11
#define GT9XXX_INT_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)       /* PH口时钟使能 */

/******************************************************************************************/

/* 与电容触摸屏连接的芯片引脚(未包含IIC引脚)
 * IO操作函数
 */
#define GT9XXX_RST(x)     do{ x ? \
                              HAL_GPIO_WritePin(GT9XXX_RST_GPIO_PORT, GT9XXX_RST_GPIO_PIN, GPIO_PIN_SET) : \
                              HAL_GPIO_WritePin(GT9XXX_RST_GPIO_PORT, GT9XXX_RST_GPIO_PIN, GPIO_PIN_RESET); \
                          }while(0)                                                       /* 复位引脚 */

#define GT9XXX_INT        HAL_GPIO_ReadPin(GT9XXX_INT_GPIO_PORT, GT9XXX_INT_GPIO_PIN)     /* 中断引脚 */


#define GT_ID_Addr 0x8140
#define GT_CFG_Addr 0x8047
#define GT_Point_Addr 0x814E


/* IIC读写命令 */
#define GT9XXX_CMD_WR       0X28        /* 写命令 */
#define GT9XXX_CMD_RD       0X29        /* 读命令 */

/* GT9XXX 部分寄存器定义  */
#define GT9XXX_CTRL_REG     0X8040      /* GT9XXX控制寄存器 */
#define GT9XXX_CFGS_REG     0X8047      /* GT9XXX配置起始地址寄存器 */
#define GT9XXX_CHECK_REG    0X80FF      /* GT9XXX校验和寄存器 */
#define GT9XXX_PID_REG      0X8140      /* GT9XXX产品ID寄存器 */


/******************************************************************************************/

void gt9xxx_init(void);
void GT_INTScan(void);
uint8_t gt9xx_RD_DATA(uint16_t addr, uint8_t len, uint8_t *value);
uint8_t gt9xx_WR_DATA(uint16_t addr, uint8_t data);

#endif

