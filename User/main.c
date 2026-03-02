#include "sys.h"
#include "delay.h"
#include "ds18b20.h"
#include "timer.h"
#include "usart1.h"
#include "gpio.h"
#include "stdbool.h"
#include "stdio.h"
#include <stdlib.h>
#include "string.h"
#include "OLED.h"

// LCD 命令在 OLED 驱动下无直接对应，定义为空实现以避免改动其它逻辑
#define LCD_Write_Com(x) ((void)0)

#define FLASH_SAVE_ADDR  ((u32)0x0800F000)  				//设置FLASH 保存地址(必须为偶数)

bool Mode = 0;//0是自动模式，1是手动模式
unsigned char temp_hight = 35,temp_low = 10,setn=0;//温度上限下限
short temperature;//温度
bool flag = 0,Twinkle = 0;
unsigned char openTime = 2;//出水时间
unsigned char volume = 2;
bool openFlag = 0;//出水标志
bool closeFlag = 0;//关闭标志
bool sendFlag = 0;
unsigned char miao=0;
bool ssflag = 0;

void STM32_FlashWriteData(void)  //STM32 Flash写入数据
{
		u16 temp_buf[2];
	  
	  temp_buf[0] = temp_low;
	  temp_buf[1] = temp_hight;
	
	  STMFLASH_Write(FLASH_SAVE_ADDR + 0x60,temp_buf,2); //存入数据
		delay_ms(100);
}

void STM32_FlashReadData(void)  //STM32 Flash读出数据
{
		u16 temp_buf[2];
	  
	  STM32F10x_Read(FLASH_SAVE_ADDR + 0x60,temp_buf,2); //读出数据
	
	  temp_low   = temp_buf[0];
	  temp_hight = temp_buf[1];
	
		delay_ms(100);
}

void STM32_FlashCheck(void)  // 检查是否是新的单片机，是的话清空存储区，否则保留
{
	  u8 comper_str[6];
		
	  STM32F10x_Read(FLASH_SAVE_ADDR + 0x10,(u16*)comper_str,5);
	  comper_str[5] = '\0';
	  if(strstr((char *)comper_str,"FDYDZ") == NULL)  //新的单片机
		{
			 STMFLASH_Write(FLASH_SAVE_ADDR + 0x10,(u16*)"FDYDZ",5); //写入“FDYDZ”，方便下次校验
			 delay_ms(50);
			 STM32_FlashWriteData();
	  }
		STM32_FlashReadData();

		delay_ms(100);
}

void WaterVolumeDislplay()//显示出水量
{
		if(volume == 2)
		{
				OLED_ShowString(2, 1, "Volume: 200ml   ");
				openTime = 2;//2秒
		}
		else if(volume == 3)
		{
				OLED_ShowString(2, 1, "Volume: 300ml   ");
				openTime = 3;//3秒
		}
		else if(volume == 4)
		{
				OLED_ShowString(2, 1, "Volume: 400ml   ");
				openTime = 4;//4秒
		}
		else if(volume == 5)
		{
				OLED_ShowString(2, 1, "Volume: 500ml   ");
				openTime = 5;//5秒
		}
}

void displayCursor()
{
		if(setn == 1)//显示设置页面
		{
				LCD_Write_Com(0x80+0x40+5);
				LCD_Write_Com(0x0f);
		}
		if(setn == 2)
		{
				LCD_Write_Com(0x80+0x40+14);
				LCD_Write_Com(0x0f);
		}
}

void keyscan()//按键扫描
{
 	if(key2 == 0)//加键按下
	{
	   delay_ms(20);
	   if(key2 == 0)
	   {
	   	  while(key2 == 0);
			  if(setn == 0)//调出水量（不在设置状态下）
				{
						if(volume < 5)volume++;
							WaterVolumeDislplay();
				}
			  if(setn == 1)
				{
						if(temp_hight - temp_low > 1)//上限必须大于下限，下限才能加
						{
							 temp_low++;	
						}	
												OLED_ShowChar(2, 5, temp_low/10+48);//显示十位
												OLED_ShowChar(2, 6, temp_low%10+48);//显示个位
			  }
				if(setn == 2)
				{
						if(temp_hight < 99)
						{
							 temp_hight++;	
						}	
												OLED_ShowChar(2, 14, temp_hight/10+48);//显示十位
												OLED_ShowChar(2, 15, temp_hight%10+48);//显示个位
			  }
	   }	
	}
	if(key3 == 0)//减键按下
	{
	   delay_ms(20);
	   if(key3 == 0)
	   {
	   	  while(key3 == 0);
			  if(setn == 0)//调出水量（不在设置状态下）
				{
						if(volume > 2)volume--;
							WaterVolumeDislplay();
				}
				if(setn == 1)
				{
						if(temp_low > 0)//下限最小到0
						{
							 temp_low--;	
						}	
												OLED_ShowChar(2, 5, temp_low/10+48);//显示十位
												OLED_ShowChar(2, 6, temp_low%10+48);//显示个位
			  }
				if(setn == 2)
				{
						if(temp_hight - temp_low > 1)//上限必须大于下限,上限才能减
						{
							 temp_hight--;	
						}	
												OLED_ShowChar(2, 14, temp_hight/10+48);//显示十位
												OLED_ShowChar(2, 15, temp_hight%10+48);//显示个位
			  }
	   }	
	}
	if(key1 == 0)//设置键按下
	{
	   delay_ms(20);
	   if(key1 == 0)
	   {
	   	  while(key1 == 0);//等待按键松开
			  beep = 0;
			  ssflag = 0;
        setn++;
			  if(setn > 2)//按下次数超过两次退出设置
				{
						setn = 0;
											LCD_Write_Com(0x0c);//光标光标 (no-op for OLED)
											OLED_ShowString(1, 1, "Temperature:   C");
												OLED_ShowString(2, 1, "                ");
					
					  STM32_FlashWriteData();//存储 
				}
				if(setn == 1)//显示设置页面
				{
											OLED_ShowString(1, 1, "  Set The Temp  ");
												OLED_ShowString(2, 1, "T-L:00C  T-H:00C");
					 
											OLED_ShowChar(2, 5, temp_low/10+48);//显示十位
												OLED_ShowChar(2, 6, temp_low%10+48);//显示个位
                    
												OLED_ShowChar(2, 14, temp_hight/10+48);
												OLED_ShowChar(2, 15, temp_hight%10+48);
				}
				displayCursor();
	   }	
	}
	if(key4 == 0)//自动和手动切换
	{
			delay_ms(20);
		  if(key4 == 0)
			{
					while(key4 == 0);
				  Mode = !Mode;
				  if(Mode==1){LED1=0;LED2=1;}
					else {LED1=1;LED2=0;WaterVolumeDislplay();}
			}
	}
}

void chushui(bool flag)//显示Open
{
	  if(flag == 1)
		{
				OLED_ShowString(2, 1, "      Open      ");
				relay2=1;//开启出水继电器
		}
		else
		{
				relay2=0;//关闭出水继电器
				OLED_ShowString(2, 1, "                ");
		}
}

bool test=0;

int main(void)
{	

		delay_init();	    //延时函数初始化	  
		delay_ms(500);       //上电瞬间加入一定延时在初始化
	  STM32_FlashCheck();
	  DS18B20_GPIO_Init(); //ds18b20引脚初始化
	  DS18B20_Init();			//初始化DS18B20
	  KEY_AND_RELAY_GPIO_Init();
		OLED_Init();         //屏幕初始化 (replaced LCD_Init)
		OLED_ShowString(1, 1, "Temperature:   C");
			OLED_ShowString(2, 1, "Volume: 200ml   ");
	  LED1 = 1;
	  Mode = 0;//自动模式
	  miao=openTime;
	  TIM3_Init(499,7199);   //定时器初始化，定时50ms
		//Tout = ((arr+1)*(psc+1))/Tclk ; 
		//Tclk:定时器输入频率(单位MHZ)
		//Tout:定时器溢出时间(单位us)

		while(1)
		{  
			 keyscan();
			 // 设置模式时让阈值闪烁：使用定时器中断翻转的 Twinkle 标志
			 if(setn == 1) {
				 if(Twinkle) {
					 OLED_ShowChar(2, 5, ' ');
					 OLED_ShowChar(2, 6, ' ');
				 } else {
					 OLED_ShowChar(2, 5, temp_low/10 + 48);
					 OLED_ShowChar(2, 6, temp_low%10 + 48);
				 }
			 } else if(setn == 2) {
				 if(Twinkle) {
					 OLED_ShowChar(2, 14, ' ');
					 OLED_ShowChar(2, 15, ' ');
				 } else {
					 OLED_ShowChar(2, 14, temp_hight/10 + 48);
					 OLED_ShowChar(2, 15, temp_hight%10 + 48);
				 }
			 } else if(setn == 0) {
				 ///////显示温度
				 OLED_ShowChar(1, 14, temperature/10+48);
				 OLED_ShowChar(1, 15, temperature%10+48);
				 if(closeFlag==1)//关闭出水继电器
				 {
					 closeFlag = 0;
					 openFlag = 0;
					 chushui(0);
					 WaterVolumeDislplay();
				 }
				 if(shuiwei == 1)//有水
				 {
					 beep = 0;
					 if(temperature <= temp_low){relay1=1;}//低于下限开启加热继电器
					 if(temperature >= temp_hight){relay1=0;}//高于上限停止
				 
					 if(ssflag == 0){ssflag=1;WaterVolumeDislplay();}//只显示一次出水量信息
					 if(Mode == 0)//在自动模式下
					 {
						 if(key5 == 0 && HW==0)//出水按键，必须在检测到有杯子的情况下才有效
						 {
							 delay_ms(10);
							 if(key5 == 0 && HW==0)
							 {
								 while(key5 == 0);//等待按键松开
							  chushui(1);//显示Open
							  miao=openTime;//时间赋值
							  openFlag = 1;
							 }
						 }
						 if(HW==1){

OLED_ShowChar(3, 14, 'n');

}

else
{
OLED_ShowChar(3, 14, 'y');
}
					 }
					 else//在手动模式下
					 {
						 if(key5 == 0&& HW==0)//出水按键，必须在检测到有杯子的情况下才有效
						 {
							 delay_ms(10);
							 if(key5 == 0)
							 {
								 chushui(1);test=0;
							 }
						 }
						 else 
						 {
							 if(test==0)chushui(0);
						 }
						 if(HW==1){
chushui(0);test=0;
OLED_ShowChar(3, 14, 'n');

}

else
{
OLED_ShowChar(3, 14, 'y');
}
					 }
				 }
				 else
				 {
					 relay1 = 0;//没有水关闭加热继电器
				  relay2=0;//关闭出水继电器
				  ssflag = 0;
				  beep = 1;//蜂鸣器提示报警
				  if(Twinkle == 0)
				    OLED_ShowString(2, 1, " Without Water! ");
				  else
				    OLED_ShowString(2, 1, "                ");
				 }
			 }
			 delay_ms(10);
		}	
}

void TIM3_IRQHandler(void)//定时器3中断服务程序，用于记录时间
{ 
	  static u16 timeCount1=0;
	  static u16 timeCount2=20;
	
		if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET) //检查指定的TIM中断发生与否:TIM 中断源 
		{ 
				TIM_ClearITPendingBit(TIM3, TIM_IT_Update); //清除中断标志位  

			  timeCount1++;
			  // 切换闪烁状态，每1秒翻转一次 (50ms*20)
			  if(timeCount1 >= 20) // 20*50ms = 1000ms
			  {
					timeCount1 = 0;
					Twinkle = !Twinkle;
			  }
			
				timeCount2++ ;
				if(timeCount2 >= 20)//1秒
				{
						timeCount2 = 0;
            temperature=ReadTemperature();
						if(openFlag == 1)//出水标志
						{
								if(HW == 1){closeFlag=1;};
								
								if(miao > 0){miao--;}
								else {closeFlag=1;miao=openTime;}
						}
						sendFlag = 1;
				}
	  }
}

