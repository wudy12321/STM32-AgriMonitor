/*
 * DHT11 驱动：PB0 同一根数据线既发启动信号，也接收温湿度。
 * 本驱动使用轮询读时序；每段等待有超时，校验通过后才把温度、湿度交给调用方。
 */
#include "dht11.h"
#include <stddef.h>

/* 等待当前电平结束，循环带超时，防止传感器断线后程序一直卡住。实际等待还包含循环开销。 */
static uint8_t DHT11_WaitWhile(GPIO_PinState level)
{
    uint16_t timeout = 100;

    while (DHT11_DQ_READ() == level)
    {
        if (timeout == 0)
        {
            return ERROR;
        }
        timeout--;
        delay_us(1);
    }
    return SUCCESS;
}

/* 上电先把线释放为上拉输入，等待主程序发起采集。 */
void DHT11_Init(void)
{
    DHT11_CLK_ENABLE();
    DHT11_DQ(1);
    DHT11_Input();
}

/* 使用开漏输出：写 0 拉低线，写 1 释放线，方便与传感器共用一根线。 */
void DHT11_Output(void)
{
    GPIO_InitTypeDef gpio_struct = {0};

    gpio_struct.Mode = GPIO_MODE_OUTPUT_OD;
    gpio_struct.Pin = DHT11_PIN;
    gpio_struct.Pull = GPIO_PULLUP;
    gpio_struct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(DHT11_PORT, &gpio_struct);
}

/* 切换为输入，让传感器驱动数据线，主控只读取电平。 */
void DHT11_Input(void)
{
    GPIO_InitTypeDef gpio_struct = {0};

    gpio_struct.Mode = GPIO_MODE_INPUT;
    gpio_struct.Pin = DHT11_PIN;
    gpio_struct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(DHT11_PORT, &gpio_struct);
}

/* 主机把线拉低约 20 毫秒再释放，通知 DHT11 开始发送一组数据。 */
void DHT11_Start(void)
{
    DHT11_Output();
    DHT11_DQ(1);
    delay_us(10);
    DHT11_DQ(0);
    delay_ms(20);
    DHT11_DQ(1);
    delay_us(20);
}

uint8_t DHT11_Check(void)
{
    DHT11_Input();

    /* 依次等待应答低电平、应答高电平和第一个数据低电平；任何一段超时都判失败。 */
    if (DHT11_WaitWhile(GPIO_PIN_SET) != SUCCESS)
    {
        return ERROR;
    }
    if (DHT11_WaitWhile(GPIO_PIN_RESET) != SUCCESS)
    {
        return ERROR;
    }
    return DHT11_WaitWhile(GPIO_PIN_SET);
}

/* 按高位在前的顺序读取八位；value 仅在整个字节成功读完后写入。 */
static uint8_t DHT11_ReadByteChecked(uint8_t *value)
{
    uint8_t data = 0;
    uint8_t bit;

    for (bit = 0; bit < 8; bit++)
    {
        if (DHT11_WaitWhile(GPIO_PIN_RESET) != SUCCESS)
        {
            return ERROR;
        }

        /* 从高电平起点等约 40 微秒：短脉冲已结束表示 0，仍为高电平表示 1。 */
        delay_us(40);
        data <<= 1;
        if (DHT11_DQ_READ() == GPIO_PIN_SET)
        {
            data |= 0x01;
        }
        if (DHT11_WaitWhile(GPIO_PIN_SET) != SUCCESS)
        {
            return ERROR;
        }
    }
    *value = data;
    return SUCCESS;
}

/* 兼容旧示例的读字节接口；它不向调用方报告错误，完整采集使用下面的 ReadData。 */
uint8_t DHT11_ReadByte(void)
{
    uint8_t value = 0;

    DHT11_ReadByteChecked(&value);
    return value;
}

/* temp、humi 是输出地址；仅返回 SUCCESS 时才更新二者，失败时保留原值。 */
uint8_t DHT11_ReadData(uint8_t *temp, uint8_t *humi)
{
    uint8_t data[5] = {0};
    uint8_t index;

    if (temp == NULL || humi == NULL)
    {
        return ERROR;
    }

    DHT11_Start();
    if (DHT11_Check() != SUCCESS)
    {
        return ERROR;
    }

    /* 五字节依次为湿度整数、湿度小数、温度整数、温度小数和校验和。 */
    for (index = 0; index < 5; index++)
    {
        if (DHT11_ReadByteChecked(&data[index]) != SUCCESS)
        {
            return ERROR;
        }
    }

    /* 前四字节相加只取低八位，应等于最后的校验字节。 */
    if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4])
    {
        return ERROR;
    }
    /* 当前实现把湿度为 0 或超过 100 的数据判作无效，不将其用于云端上报。 */
    if (data[0] == 0 || data[0] > 100)
    {
        return ERROR;
    }

    /* 当前物模型使用整数温湿度，这里只取两项整数部分。 */
    *temp = data[2];
    *humi = data[0];
    return SUCCESS;
}
