/*
 * 当前 Project1 工程的主程序，从这里开始阅读。
 * 流程：初始化硬件 → 本地采集自检 → 连接热点和 OneNET → 周期上报并处理 LED 指令。
 * 名字保留了早期 AT 测试的命名，实际已经包含当前演示的完整主循环。
 */
#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"
#include "./SYSTEM/usart/usart.h"
#include "./BSP/WIFI/esp8266_uart.h"
#include "./BSP/DHT11/dht11.h"
#include "./BSP/LIGHT/light.h"
#include "./BSP/LED/led.h"
#include "../APP/app_onenet.h"
#include "user_config.h"

/* 分别采集温湿度和光照；有效标志供上报函数判断，失败的读数不会作为新数据上传。 */
static void ReadAndPrintSensors(EnvironmentReading *reading)
{
    reading->dht_valid = DHT11_ReadData(&reading->temperature, &reading->humidity) == SUCCESS;
    if (reading->dht_valid)
    {
        printf("[DHT11 PASS] Temp=%u C, Humi=%u %%RH\r\n",
               (unsigned int)reading->temperature, (unsigned int)reading->humidity);
    }
    else
    {
        printf("[DHT11 FAIL] Check PB0, 3.3V and GND\r\n");
    }
    reading->light_valid = Light_ReadRaw(&reading->light) == SUCCESS;
    if (reading->light_valid)
    {
        printf("[LIGHT PASS] ADC=%u on PA1, averaged over 8 samples\r\n",
               (unsigned int)reading->light);
    }
    else
    {
        printf("[LIGHT FAIL] ADC reading failed\r\n");
    }
}

int main(void)
{
    /* 编译时把本地配置拼成 AT 指令；密码与 Token 只填在 Git 忽略的 user_config.h。 */
    char join_command[] = "AT+CWJAP=\"" WIFI_SSID "\",\"" WIFI_PWD "\"";
    char mqtt_configuration[] = "AT+MQTTUSERCFG=0,1,\"" ONENET_DEVICE_NAME
                                "\",\"" ONENET_PROID "\",\"" ONENET_ACCESS_KEY
                                "\",0,0,\"\"";
    char mqtt_connection[128];
    EnvironmentReading reading = {0};
    uint8_t startup_sample;
    uint8_t flash;
    uint32_t last_sample;

    /* 先启用 HAL 毫秒节拍，再把 8 MHz 外部晶振经 PLL 配成 72 MHz 系统时钟。 */
    HAL_Init();
    sys_stm32_clock_init(RCC_PLL_MUL9);
    delay_init(72);
    usart_init(115200);
    LED_Init();

    printf("\r\nSTM32 environment and LED test started\r\n");
    printf("[LED TEST] PC13 active-low, flashing three times\r\n");
    /* PC13 低电平亮：闪三次用于确认程序已启动，之后保持关灯等待云端控制。 */
    for (flash = 0; flash < 3; flash++)
    {
        LED_On();
        delay_ms(200);
        LED_Off();
        delay_ms(200);
    }
    /* USART1 给电脑打印日志，USART3 与 ESP8266 通信，两路都是 115200、8N1。 */
    ESP8266_UART_Init();
    DHT11_Init();
    if (Light_Init() != SUCCESS)
    {
        printf("[LIGHT FAIL] ADC initialization failed\r\n");
    }
    printf("UART1 PA9 debug, UART3 PB10/PB11 ESP8266, 115200 8N1\r\n");
    printf("DHT11 DAT PB0, light AO PA1, modules powered from 3.3V\r\n");
    /* 给传感器留出上电稳定时间，再连续取三组读数，方便先排查接线问题。 */
    delay_ms(2000);
    for (startup_sample = 0; startup_sample < 3; startup_sample++)
    {
        ReadAndPrintSensors(&reading);
        delay_ms(2500);
    }

    /* 以下 while 在启动阶段失败会重试；AT 超时由 AppOneNet_Command 控制。 */
    while (AppOneNet_Command("AT", 3000) != SUCCESS)
    {
        delay_ms(2000);
    }
    while (AppOneNet_Command("AT+RST", 3000) != SUCCESS)
    {
        delay_ms(2000);
    }
    delay_ms(2000);
    AppOneNet_Command("AT+GMR", 3000);
    /* 关闭模块回显，后续返回信息更清楚，也避免凭据随 AT 回显进入日志。 */
    while (AppOneNet_Command("ATE0", 3000) != SUCCESS)
    {
        delay_ms(2000);
    }
    /* Station 模式：ESP8266 作为客户端连接手机热点，而不是自己建立热点。 */
    while (AppOneNet_Command("AT+CWMODE=1", 3000) != SUCCESS)
    {
        delay_ms(2000);
    }
    printf("Connecting to Wi-Fi SSID %s\r\n", WIFI_SSID);
    while (AppOneNet_Command(join_command, 20000) != SUCCESS)
    {
        delay_ms(5000);
    }
    AppOneNet_Command("AT+CWJAP?", 3000);
    AppOneNet_Command("AT+CIFSR", 3000);
    /* 配置 MQTT 身份：设备名对应 client ID，产品 ID 对应用户名，Token 对应密码。 */
    printf("Connecting to OneNET product %s device %s\r\n", ONENET_PROID, ONENET_DEVICE_NAME);
    while (AppOneNet_Command(mqtt_configuration, 3000) != SUCCESS)
    {
        delay_ms(5000);
    }
    snprintf(mqtt_connection, sizeof(mqtt_connection),
             "AT+MQTTCONN=0,\"%s\",%u,1",
             ONENET_MQTT_TCP_SERVER, (unsigned int)ONENET_MQTT_TCP_PORT);
    while (AppOneNet_Command(mqtt_connection, 30000) != SUCCESS)
    {
        delay_ms(5000);
    }
    /* 同时订阅“上报结果”和“属性设置”，才能确认数据入云并接收开关灯指令。 */
    while (AppOneNet_Subscribe() != SUCCESS)
    {
        delay_ms(5000);
    }
    printf("[READY] OneNET telemetry and LED control subscriptions established\r\n");

    /* 让进入主循环后的第一轮立即采样；无符号减法也能处理毫秒计数器的一次回绕。 */
    last_sample = HAL_GetTick() - 5000;
    while (1)
    {
        /* 每轮先处理云端数据和待发送应答，不必等到下一次五秒采样才处理开关灯。 */
        AppOneNet_Service();
        if ((uint32_t)(HAL_GetTick() - last_sample) >= 5000)
        {
            /* 约每五秒采集并上报；网络等待是阻塞式的，实际周期可能更长。 */
            last_sample = HAL_GetTick();
            ReadAndPrintSensors(&reading);
            AppOneNet_Publish(&reading);
        }
        delay_ms(10);
    }
}
