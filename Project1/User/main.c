/*
 * 历史天气与 OLED 示例入口，不是当前 Project1 目标所编译的 main。
 * 当前演示请从 User/esp8266_at_test.c 阅读；本文件保留为课程学习参考。
 */
#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"
//引入按键
#include "./BSP/KEY/key.h"

//引入OLED
#include "./BSP/OLED/oled.h"
//引入ONENET
#include "./BSP/WIFI/onenet_mqtt.h"

//OLED显示固定模板内容
void OLED_ShowInfo(void);
//OLED更新显示数据
void OLED_UpdateInfo(int16_t temp,uint8_t humi,uint8_t led);

int main()
{
    //框架初始化
    HAL_Init();
    //时钟源配置，总线时钟分频配置
    sys_stm32_clock_init(RCC_PLL_MUL9);
    //延时函数初始化
    delay_init(72);
    //串口外设初始化，用于打印提示信息
    usart_init(115200);
	
    //初始化按键
    KEY_Init();
		//KEY_IT_Init();
    //初始化Led
    LED_Init();

    //初始化OLED
    OLED_Init();
    OLED_Clear();
    //显示模板内容
    OLED_ShowInfo();


    //初始化，并连接onenet服务器
    ONENET_Init();
    //订阅下发指令
    ONENET_Sub();

    //定义温度湿度变量
    int16_t temp = 0;
    uint8_t humi = 0;
    uint8_t weather_valid = 0;

    //定义变量控制上传频率
    uint16_t delay_count = 20;
    uint16_t weather_count = 600;
    uint8_t key_held = 0;
    printf("PA12 ready: toggle PA0 LED\r\n");
		
    while(1)
    {
        if(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_12)==GPIO_PIN_SET)
        {
            key_held = 0;
        }
        /* 中断只记录按下事件，在主循环延时去抖；key_held 防止长按时重复翻转。 */
        if(key_press_pending)
        {
            delay_ms(20);
            key_press_pending = 0;
            if(!key_held && HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_12)==GPIO_PIN_RESET)
            {
                key_held = 1;
                LED_Toggle();
                OLED_UpdateInfo(temp,humi,led_state);
                printf("PA12 pressed, LED=%s\r\n",led_state ? "ON" : "OFF");
            }
        }		
        //控制上传节奏
        /* 用主循环次数控制天气请求间隔；网络等待也占时间，所以不是精确的六十秒定时。 */
        if(weather_count>=600)
        {
            if(ESP8266_FetchWeather(&temp,&humi)==SUCCESS)
            {
                weather_valid = 1;
                OLED_UpdateInfo(temp,humi,led_state);
            }
            else
            {
                printf("Gaode weather read failed; retry in about 60 seconds\r\n");
            }
            weather_count = 0;
        }
        weather_count++;
        /* 只有曾成功获取天气后才上报，避免上电初值 0 被误认为有效天气。 */
        if(delay_count>=20)
        {
            if(weather_valid) ONENET_Pub(temp,humi,led_state);
            delay_count = 0;
        }

        delay_count++;
        //按固定频率获取下发指令，并解析
        uint8_t isUpdate = 0;
        ONENET_Process_CMD(&isUpdate);

        //如果解析指令之后，更新了设备（led,beep）状态
        if(isUpdate)
        {
            //更新显示屏内容
            OLED_UpdateInfo(temp,humi,led_state);
        }
				
				delay_ms(100);
    }
}

//OLED显示固定模板内容
void OLED_ShowInfo(void)
{
	//温(0) 湿(1) 度(2) 台(3) 灯(4) 亮(5) 灭(6) ℃(7) ：(8)
	OLED_ShowChinese(0,0,0); //温
	OLED_ShowChinese(1,0,2); //度
	OLED_ShowChinese(2,0,8); //：
	OLED_ShowString(6,0,(uint8_t*)"  ");
	OLED_ShowChinese(5,0,7); // ℃
	
	OLED_ShowChinese(0,1,1); //湿
	OLED_ShowChinese(1,1,2); //度
	OLED_ShowChinese(2,1,8); //：
	OLED_ShowString(6,1,(uint8_t*)"  ");
	OLED_ShowString(9,1,(uint8_t *)"%"); //%
	
	OLED_ShowChinese(0,2,3); //台
	OLED_ShowChinese(1,2,4); //灯
	OLED_ShowChinese(2,2,8); //：
	OLED_ShowString(6,2,(uint8_t*)"  "); //亮/灭
}
//OLED更新显示数据
void OLED_UpdateInfo(int16_t temp,uint8_t humi,uint8_t led)
{
	char value[8];
    snprintf(value,sizeof(value),"%4d",temp);
    OLED_ShowString(6,0,(uint8_t *)value);
	snprintf(value,sizeof(value),"%3u",humi);
    OLED_ShowString(6,1,(uint8_t *)value);
	OLED_ShowChinese(3,2,led?5:6); //亮/灭
}
