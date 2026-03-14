#include "scheduler.h"

uint8_t task_num;

typedef struct 
{
    void(*task_func)(void);
    uint32_t task_time;
    uint32_t last_time;
}task_t;

static task_t task_scheduler[] =
{
	{led_proc,1000,0},
	{btn_task,10,0},
	{oled_proc,500,0},	
	{read_speed_proc,20,0},
	
	//{uart_proc,10,0},
	//{wushua_kongzhi,5,0},
};

void init_scheduler(void)
{
    task_num = sizeof(task_scheduler)/sizeof(task_t);
}

void scheduler_run(void)
{
    
    for(int i=0; i<task_num; i++)
    {
				uint32_t scheduler_time = HAL_GetTick();
        if(scheduler_time >=task_scheduler[i].task_time + task_scheduler[i].last_time)
        {
            task_scheduler[i].task_func();
            task_scheduler[i].last_time = scheduler_time;
        }
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    // 检查是不是 TIM9 触发的中断
    if (htim->Instance == TIM9)
    {
        //velocityOpenloop(5.0f);//开环测试
				//Motor_Loop_FOC_Velocity(10.0f);
    }
}


void init_all(void)
{
	
	//========================u8g2?????===============================
//  u8g2_Setup_ssd1306_i2c_128x64_noname_f(&u8g2, U8G2_R0, u8x8_byte_hw_i2c, u8g2_gpio_and_delay_stm32);

//  u8g2_InitDisplay(&u8g2);

//  u8g2_SetPowerSave(&u8g2, 0);

	//=======================================================================
//	init_scheduler();
	

	
	HAL_GPIO_WritePin(GPIOE,GPIO_PIN_10,GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_15,GPIO_PIN_SET);
	
	DWT_Timer_Init(); 
	
	AS5600_I2C_Init_Config(&encoder1, AS5600_I2C_Config); // 加载默认寄存器配置
  AS5600_I2C_Init_HW(&encoder1, &hi2c2);                // 绑定到 hi2c2
  AS5600_I2C_Sensor_init(&encoder1);                    // 初始化传感器状态

  // 3. 配置编码器 2 (连接在 I2C3)
  AS5600_I2C_Init_Config(&encoder2, AS5600_I2C_Config); // 加载默认寄存器配置
  AS5600_I2C_Init_HW(&encoder2, &hi2c3);                // 绑定到 hi2c3
  AS5600_I2C_Sensor_init(&encoder2);                    // 初始化传感器状态
	
	PWM_Init_All();
	// 初始化滤波器，设置时间常数为 0.1
	LPF_Init(&lpf1, 0.1f); 
	LPF_Init(&lpf2, 0.1f);
	
	speed3 = 5;

	// 2. 初始化 PID 参数 (假设 P=0.1, I=2.0, 电压限制=12V, 斜率限制=100)
	//PID_Init(&pid_motor1, 0.1f, 2.0f, 12.0f, 100.0f);
	//PID_Init(&pid_motor1, 0.15f, 4.0f, 12.0f, 100.0f);
  //PID_Init(&pid_motor2, 0.15f, 2.5f, 12.0f, 100.0f); // 甚至可以给第二个电机不同的参数
	
	//Motor_Pre_Init();
	//Motor_Init_FOC();

	//HAL_TIM_Base_Start_IT(&htim9); //开启定时器9中断
	


}



