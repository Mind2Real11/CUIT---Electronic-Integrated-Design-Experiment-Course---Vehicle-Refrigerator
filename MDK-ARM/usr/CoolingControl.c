#include "CoolingControl.h"
#include "PID.h"
#include "tim.h"

static int32_t i32CoolingTargetTenths_ = 200;
static PID_t sCoolingPid_ = {
    .Kp = 5.0f,
    .Ki = 0.1f,
    .Kd = 0.0f,
    .OutMin = -99.0f,
    .OutMax = 0.0f
};
static float fCoolingTemperature_;
static bool bCoolingReadingValid_;
static bool bCoolingPwmStarted_;
static bool bHasPreviousSample_;
static uint32_t u32PreviousSampleTick_;

float fCooling_GetTarget(void)
{
    return (float)i32CoolingTargetTenths_ / 10.0f;
}

float fCooling_GetOutput(void)
{
    return sCoolingPid_.Out;
}

static void Cooling_ResetPid(void)
{
    PID_Init(&sCoolingPid_);
    bHasPreviousSample_ = false;
}

static void Cooling_UpdatePid(float fTarget)
{
    const uint32_t u32Now = HAL_GetTick();
    float fDeltaSeconds = 0.0f;
    if (bHasPreviousSample_)
    {
        fDeltaSeconds = (float)(u32Now - u32PreviousSampleTick_) / 1000.0f;
    }
    u32PreviousSampleTick_ = u32Now;
    bHasPreviousSample_ = true;

    sCoolingPid_.Target = fTarget;
    sCoolingPid_.Actual = fCoolingTemperature_;
    PID_UpdateTimed(&sCoolingPid_, fDeltaSeconds);
}

/* TIM1_CH1 on PA8 controls Q1 and the thermoelectric module on P1. */
static void Cooling_ApplyControl(void)
{
    const float fTarget = fCooling_GetTarget();
    if (!bCoolingReadingValid_ || fCoolingTemperature_ <= fTarget)
    {
        if (bCoolingPwmStarted_)
        {
            __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0U);
        }
        Cooling_ResetPid();
        return;
    }

    if (!bCoolingPwmStarted_)
    {
        MX_TIM1_Init();
        if (HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1) != HAL_OK)
        {
            Error_Handler();
            return;
        }
        bCoolingPwmStarted_ = true;
    }

    if (fCoolingTemperature_ > fTarget + 1.0f)
    {
        Cooling_ResetPid();
        sCoolingPid_.Out = sCoolingPid_.OutMin;
    }
    else
    {
        Cooling_UpdatePid(fTarget);
    }

    /* A negative PID output represents cooling demand. */
    const float fCoolingDuty = -sCoolingPid_.Out;
    const uint32_t u32PeriodCounts = htim1.Init.Period + 1U;
    const uint32_t u32Compare = (uint32_t)(fCoolingDuty * u32PeriodCounts / 100.0f + 0.5f);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, u32Compare);
}

void Cooling_UpdateReading(float fTemperature, bool bValid)
{
    fCoolingTemperature_ = fTemperature;
    bCoolingReadingValid_ = bValid;
    Cooling_ApplyControl();
}

void Cooling_AdjustTarget(int32_t i32DeltaTenths)
{
    i32CoolingTargetTenths_ += i32DeltaTenths;
    Cooling_ResetPid();
    Cooling_ApplyControl();
}
