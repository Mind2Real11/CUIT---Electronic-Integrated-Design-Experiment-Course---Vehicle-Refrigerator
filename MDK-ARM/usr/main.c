#include "main.h"
#include "gpio.h"
#include "stm32f1xx_hal.h"
#include "OLED.h"
#include "tim.h"
#include "Key.h"
#include "i2c.h"
#include "MYI2C.h"

void SystemClock_Config(void);
static uint8_t u8KeyNum;
static volatile uint8_t aht_scan_pending;

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_TIM4_Init();
    MX_I2C1_Init();
    MYI2C_Init(&SENx, 500, 0x38);
    Key_Init();
    if (HAL_TIM_Base_Start_IT(&htim4) != HAL_OK)
    {
        Error_Handler();
    }

    OLED_Init();
    OLED_Printf(0, 0, OLED_6X8, "test1");
    OLED_Printf(0, 16, OLED_6X8, "T: --");
    OLED_Update();
    while (1)
    {
        uint8_t scan_pending;
        uint32_t primask = __get_PRIMASK();
        __disable_irq();
        scan_pending = aht_scan_pending;
        aht_scan_pending = 0;
        __set_PRIMASK(primask);
        if (scan_pending)
        {
            uint8_t previous_step = SENx.Step;
            MYI2C_Handle(&SENx);
            if (previous_step == SENSOR_MEASURE && SENx.Step == SENSOR_COMPLETE && SENx.ErrFlag == 0)
            {
                OLED_ClearArea(0, 16, 128, 8);
                OLED_Printf(0, 16, OLED_6X8, "T:%.6f", SENx.T);
                OLED_UpdateArea(0, 16, 128, 8);
            }
        }
        u8KeyNum = Key_GetNum();
        if (u8KeyNum != 0)
        {
            OLED_Printf(0, 8, OLED_6X8, "key%d", u8KeyNum);
            OLED_UpdateArea(0, 8, 30, 8);
        }
    }
    return 0;
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM4)
    {
        static uint8_t aht_tick_count;
        Key_Tick();
        if (++aht_tick_count >= MYI2C_Tick)
        {
            aht_tick_count = 0;
            aht_scan_pending = 1;
        }
    }
}
