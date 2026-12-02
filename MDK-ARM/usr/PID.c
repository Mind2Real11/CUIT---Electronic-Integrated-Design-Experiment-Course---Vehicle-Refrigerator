#include "PID.h"

/**
  * 函    数：PID初始化
  * 参    数：p 指定结构体的地址
  * 返 回 值：无
  */
void PID_Init(PID_t *p)
{
	/*把PID表示状态的参数清零，避免之前遗留的参数对本次启动造成影响*/
	p->Target = 0;
	p->Actual = 0;
	p->Out = 0;
	p->Error0 = 0;
	p->Error1 = 0;
	p->ErrorInt = 0;
}

/**
  * 函    数：PID计算及结构体变量值更新
  * 参    数：p 指定结构体的地址
  * 返 回 值：无
  */
void PID_Update(PID_t *p)
{
    PID_UpdateTimed(p, 1.0f);
}

void PID_UpdateTimed(PID_t *p, float fDeltaSeconds)
{
    p->Error1 = p->Error0;
    p->Error0 = p->Target - p->Actual;

    float fBaseOutput = p->Kp * p->Error0;
    if (p->Kd != 0.0f && fDeltaSeconds > 0.0f)
    {
        fBaseOutput += p->Kd * (p->Error0 - p->Error1) / fDeltaSeconds;
    }

    if (p->Ki == 0.0f)
    {
        p->ErrorInt = 0.0f;
    }
    else if (fDeltaSeconds > 0.0f)
    {
        const float fIntegralChange = p->Error0 * fDeltaSeconds;
        const float fOutputChange = p->Ki * fIntegralChange;
        const float fCandidateOutput = fBaseOutput + p->Ki * p->ErrorInt + fOutputChange;

        /* Skip integration that would drive the output further past a limit. */
        if (!((fCandidateOutput > p->OutMax && fOutputChange > 0.0f) ||
              (fCandidateOutput < p->OutMin && fOutputChange < 0.0f)))
        {
            p->ErrorInt += fIntegralChange;
        }
    }

    p->Out = fBaseOutput + p->Ki * p->ErrorInt;
    if (p->Out > p->OutMax)
    {
        p->Out = p->OutMax;
    }
    if (p->Out < p->OutMin)
    {
        p->Out = p->OutMin;
    }
}
