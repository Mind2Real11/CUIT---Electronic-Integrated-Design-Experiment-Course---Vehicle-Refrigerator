#include "main.h"
#include "Key.h"

/*全局变量，用于存储按键键码*/
volatile uint8_t Key_Num;

/**
  * 函    数：按键初始化
  * 参    数：无
  * 返 回 值：无
  */
void Key_Init(void)
{
	/* GPIO input and pull-ups are configured by MX_GPIO_Init. */
}

/**
  * 函    数：获取全局变量定义的按键键码
  * 参    数：无
  * 返 回 值：按键键码
  */
uint8_t Key_GetNum(void)
{
	uint8_t Temp;
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	Temp = Key_Num;
	Key_Num = 0;
	__set_PRIMASK(primask);
	return Temp;
}

/**
  * 函    数：获取按键状态
  * 参    数：无
  * 返 回 值：有按键按下，直接返回键码（非阻塞），没有按键按下，返回0
  */
uint8_t Key_GetState(void)
{
	if (HAL_GPIO_ReadPin(k1_GPIO_Port, k1_Pin) == 0)		//如果PB12引脚电平为0
	{
		return 1;		//直接返回键码1
	}
	if (HAL_GPIO_ReadPin(k2_GPIO_Port, k2_Pin) == 0)		//如果PB13引脚电平为0
	{
		return 2;		//直接返回键码2
	}
	if (HAL_GPIO_ReadPin(k3_GPIO_Port, k3_Pin) == 0)		//如果PB14引脚电平为0
	{
		return 3;		//直接返回键码3
	}
	if (HAL_GPIO_ReadPin(k4_GPIO_Port, k4_Pin) == 0)		//如果PB15引脚电平为0
	{
		return 4;		//直接返回键码4
	}
	return 0;			//没有if成立，表示没有按键按下，默认返回0
}

/**
  * 函    数：用于驱动按键模块运行的自定义按键定时中断函数
  * 参    数：无
  * 返 回 值：无
  * 注意事项：此函数必须在主程序中每隔1ms自动执行一次
  */
void Key_Tick(void)
{
	/*定义静态变量（默认初值为0，函数退出后保留值和存储空间）*/
	static uint8_t Count;					//用于计次分频
	static uint8_t CurrState, PrevState;	//保存按键本次状态和上次状态
	
	Count ++;			//计次自增
	if (Count >= 20)	//如果计次20次，则if成立，即if每隔20ms进一次
	{
		Count = 0;		//计次清零，便于下次计次
		
		/*获取按键的本次状态和上次状态*/
		PrevState = CurrState;			//获取上次状态
		CurrState = Key_GetState();		//获取本次状态
		
		/*如果本次状态的键码为0，且上次键码不为0，即检测到按键松手瞬间*/
		if (CurrState == 0 && PrevState != 0)
		{
			/*将上次状态的键码复制给全局变量，后续读取此变量，即可得知哪个按键按下了*/
			Key_Num = PrevState;
		}
	}
}
