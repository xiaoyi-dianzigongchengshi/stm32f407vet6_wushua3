#include <math.h>
#include <stdlib.h>
#include "DFOC.h"


#define PI         3.14159265359f
#define _3PI_2     4.71238898f
#define _1_SQRT3 	 0.57735026919f
#define _2_SQRT3   1.15470053838f

float Ua=0,Ub=0,Uc=0,Ualpha=0,Ubeta=0,dc_a=0,dc_b=0,dc_c=0;
float voltage_limit2 = 12;
float voltage_power_supply2 = 0;
float zero_electric_Angle=0.0;

int pp = 7;
int Dir = 1;


//限制幅值
float constrain(float amt, float low, float high)
{
	 return ((amt<low)?(low):((amt)>(high)?(high):(amt)));
}

//将角度归化到0-2PI
float normalizeAngle(float angle)
{
	float a = fmod(angle, 2*PI);
	return ((a>=0) ? a : (a + 2*PI));
}

float electricAngle(void)
{
	return normalizeAngle((AS5600_I2C_getSensorAngle(&encoder1) * pp * Dir) - zero_electric_Angle);
}

void SetPwm(float Ua, float Ub, float Uc)
{
	float U_a=0.0;
	float U_b=0.0;
	float U_c=0.0;
	
	U_a = constrain(Ua, 0.0f, voltage_limit2);
	U_b = constrain(Ub, 0.0f, voltage_limit2);
	U_c = constrain(Uc, 0.0f, voltage_limit2);
	
	dc_a = constrain(U_a / voltage_power_supply2, 0.0f, 1.0f);
	dc_b = constrain(U_b / voltage_power_supply2, 0.0f, 1.0f);
	dc_c = constrain(U_c / voltage_power_supply2, 0.0f, 1.0f);
	

	Set_MOTOR1_Compare(MOTOR1_CHANNEL_U,dc_a * 2400.0f);
  Set_MOTOR1_Compare(MOTOR1_CHANNEL_V,dc_b * 2400.0f);
  Set_MOTOR1_Compare(MOTOR1_CHANNEL_W,dc_c * 2400.0f);
}

//FOC核心算法，克拉克逆变换/帕克逆变换
void SetPhaseVoltage(float Uq, float Ud, float angle_el)
{
//	angle_el = normalizeAngle(angle_el);
	
	Ualpha = -Uq*sin(angle_el);
	Ubeta = Uq*cos(angle_el);
	
	Ua = Ualpha + voltage_power_supply2 / 2;
	Uc = (sqrt(3)*Ubeta - Ualpha) / 2 + voltage_power_supply2 / 2;
	Ub = -(Ualpha + sqrt(3)*Ubeta) / 2 + voltage_power_supply2 / 2;
	
	SetPwm(Ua,Ub,Uc);
	
}

void Check_Sensor(void)
{
	SetPhaseVoltage(3, 0, _3PI_2);
	HAL_Delay(2000);
	zero_electric_Angle = electricAngle();
	SetPhaseVoltage(0, 0, _3PI_2);
	//Serial_SendFloatNumber(zero_electric_Angle,2, 2);
	HAL_Delay(500);
}

void FOC_Init(float power)
{
	voltage_power_supply2 = power;
	
	Check_Sensor(); //电机校准0电角度
}
       
#define  limit            6.3
#define  Output_ramp      10000

//限幅
float  _constrain(float amt, float low, float high)    
{
	return ((amt<low)?(low):((amt)>(high)?(high):(amt)));
}


// 速度环
float Kp = 5.0;
float Ki = 2.2;
float Kd = 0.0;
void Set_Velocity(float Target)
{
	speed1 = AS5600_I2C_Sensor_getVelocity(&encoder1);
	
	float Vel = LPF_Update(&lpf1, speed1);
  float Uq  = PID_velocity(&pid_motor1, Dir*(Target - Vel));	
	SetPhaseVoltage(Uq,0,electricAngle());
}



