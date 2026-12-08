#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"
#include "./SYSTEM/usart/usart.h"
#include "./BSP/WIFI/esp8266_uart.h"
#include "./BSP/DHT11/dht11.h"
#include "./BSP/LIGHT/light.h"
#include "./BSP/LED/led.h"
#include "../APP/app_onenet.h"
#include "user_config.h"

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
    char join_command[] = "AT+CWJAP=\"" WIFI_SSID "\",\"" WIFI_PWD "\"";
    char mqtt_configuration[] = "AT+MQTTUSERCFG=0,1,\"" ONENET_DEVICE_NAME
                                "\",\"" ONENET_PROID "\",\"" ONENET_ACCESS_KEY
                                "\",0,0,\"\"";
    char mqtt_connection[128];
    EnvironmentReading reading = {0};
    uint8_t startup_sample;
    uint8_t flash;
    uint32_t last_sample;

    HAL_Init();
    sys_stm32_clock_init(RCC_PLL_MUL9);
    delay_init(72);
    usart_init(115200);
    LED_Init();

    printf("\r\nSTM32 environment and LED test started\r\n");
    printf("[LED TEST] PC13 active-low, flashing three times\r\n");
    for (flash = 0; flash < 3; flash++)
    {
        LED_On();
        delay_ms(200);
        LED_Off();
        delay_ms(200);
    }
    ESP8266_UART_Init();
    DHT11_Init();
    if (Light_Init() != SUCCESS)
    {
        printf("[LIGHT FAIL] ADC initialization failed\r\n");
    }
    printf("UART1 PA9 debug, UART3 PB10/PB11 ESP8266, 115200 8N1\r\n");
    printf("DHT11 DAT PB0, light AO PA1, modules powered from 3.3V\r\n");
    delay_ms(2000);
    for (startup_sample = 0; startup_sample < 3; startup_sample++)
    {
        ReadAndPrintSensors(&reading);
        delay_ms(2500);
    }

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
    while (AppOneNet_Command("ATE0", 3000) != SUCCESS)
    {
        delay_ms(2000);
    }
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
    while (AppOneNet_Subscribe() != SUCCESS)
    {
        delay_ms(5000);
    }
    printf("[READY] OneNET telemetry and LED control subscriptions established\r\n");

    last_sample = HAL_GetTick() - 5000;
    while (1)
    {
        AppOneNet_Service();
        if ((uint32_t)(HAL_GetTick() - last_sample) >= 5000)
        {
            last_sample = HAL_GetTick();
            ReadAndPrintSensors(&reading);
            AppOneNet_Publish(&reading);
        }
        delay_ms(10);
    }
}
