#include "main.h"
#include "gpio.h"
#include "stm32f1xx_hal.h"
#include "OLED.h"
#include "tim.h"
#include "Key.h"
#include "i2c.h"
#include "MYI2C.h"
#include "CoolingControl.h"

void SystemClock_Config(void);
static volatile uint8_t aht_scan_pending;

enum
{
    OLED_TARGET_Y = 0,
    OLED_READ_T_Y = 8,
    OLED_OUT_Y = 16,
    OLED_ROW_HEIGHT = 8,
    OLED_ROW_WIDTH = 128
};

static const int8_t i8TargetSteps_[] = {0, 1, -1, 10, -10};

static void DisplayTarget(void)
{
    OLED_ClearArea(0, OLED_TARGET_Y, OLED_ROW_WIDTH, OLED_ROW_HEIGHT);
    OLED_Printf(0, OLED_TARGET_Y, OLED_6X8, "Target:%.1f", (double)fCooling_GetTarget());
}

static void DisplayReading(float fTemperature, bool bValid)
{
    OLED_ClearArea(0, OLED_READ_T_Y, OLED_ROW_WIDTH, OLED_ROW_HEIGHT);
    if (bValid)
    {
        OLED_Printf(0, OLED_READ_T_Y, OLED_6X8, "ReadT:%.2f", (double)fTemperature);
    }
    else
    {
        OLED_ShowString(0, OLED_READ_T_Y, "ReadT:--", OLED_6X8);
    }
}

static void DisplayOutput(void)
{
    OLED_ClearArea(0, OLED_OUT_Y, OLED_ROW_WIDTH, OLED_ROW_HEIGHT);
    OLED_Printf(0, OLED_OUT_Y, OLED_6X8, "Out:%.1f", (double)fCooling_GetOutput());
}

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
    OLED_Clear();
    DisplayTarget();
    DisplayReading(0.0f, false);
    DisplayOutput();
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
            MYI2C_Handle(&SENx);
        }
        const uint8_t u8KeyNum = Key_GetNum();
        if (u8KeyNum != 0U && u8KeyNum < sizeof(i8TargetSteps_) / sizeof(i8TargetSteps_[0]))
        {
            Cooling_AdjustTarget(i8TargetSteps_[u8KeyNum]);
            DisplayTarget();
            DisplayOutput();
            OLED_UpdateArea(0, OLED_TARGET_Y, OLED_ROW_WIDTH, OLED_ROW_HEIGHT);
            OLED_UpdateArea(0, OLED_OUT_Y, OLED_ROW_WIDTH, OLED_ROW_HEIGHT);
        }
    }
    return 0;
}

void MYI2C_MeasurementComplete(const MYI2C_Struct *pst)
{
    if (pst != &SENx)
    {
        return;
    }

    const bool bValid = pst->ErrFlag == 0U;
    Cooling_UpdateReading(pst->T, bValid);
    DisplayReading(pst->T, bValid);
    DisplayOutput();
    OLED_UpdateArea(0, OLED_READ_T_Y, OLED_ROW_WIDTH, 2 * OLED_ROW_HEIGHT);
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
