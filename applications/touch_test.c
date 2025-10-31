#include <stdio.h>
#include <rtdevice.h>
#include <board.h>

#include "gt9xxx.h"
#include "touch_test.h"

#define THREAD_PRIORITY   25
#define THREAD_STACK_SIZE 1024
#define THREAD_TIMESLICE  5

rt_sem_t gt911_sem = RT_NULL;static rt_thread_t  gt911_thread = RT_NULL;

static void gt911_entry(void *parameter)
{

    while (1)
    {
        rt_sem_take(gt911_sem, RT_WAITING_FOREVER);
		GT_INTScan();
    }
}

void EXTI15_10_IRQHandler(void)
{
    rt_interrupt_enter();

    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_11);

    rt_interrupt_leave();
}


void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GT9XXX_INT_GPIO_PIN)
    {
		rt_sem_release(gt911_sem);

    }
}

int gt911_sample(void)
{

//	gt9xxx_init();
	
    gt911_sem = rt_sem_create("dsem", 0, RT_IPC_FLAG_FIFO);

    if (gt911_sem == RT_NULL)
    {
        rt_kprintf("create dynamic semaphore failed.\n");
        return -1;
    }	
	
	GPIO_InitTypeDef gpio_struct;
	gpio_struct.Pin = GPIO_PIN_11;
    gpio_struct.Mode = GPIO_MODE_IT_FALLING;
    gpio_struct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GT9XXX_INT_GPIO_PORT, &gpio_struct);
  
    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
	
	
    gt911_thread = rt_thread_create("gt911",
                                     gt911_entry,
                                     RT_NULL,
                                     THREAD_STACK_SIZE,
                                     THREAD_PRIORITY,
                                     THREAD_TIMESLICE);

    if (gt911_thread != RT_NULL)
        rt_thread_startup(gt911_thread);
	

    return 0;
}
