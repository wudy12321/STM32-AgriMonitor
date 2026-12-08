#include "dht11.h"
#include <stddef.h>

/* Each signal wait is bounded so a disconnected sensor cannot block the app. */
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

void DHT11_Init(void)
{
    DHT11_CLK_ENABLE();
    DHT11_DQ(1);
    DHT11_Input();
}

void DHT11_Output(void)
{
    GPIO_InitTypeDef gpio_struct = {0};

    gpio_struct.Mode = GPIO_MODE_OUTPUT_OD;
    gpio_struct.Pin = DHT11_PIN;
    gpio_struct.Pull = GPIO_PULLUP;
    gpio_struct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(DHT11_PORT, &gpio_struct);
}

void DHT11_Input(void)
{
    GPIO_InitTypeDef gpio_struct = {0};

    gpio_struct.Mode = GPIO_MODE_INPUT;
    gpio_struct.Pin = DHT11_PIN;
    gpio_struct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(DHT11_PORT, &gpio_struct);
}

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

    /* Wait for the response low, response high, then the first data low. */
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

        /* A zero pulse ends before 40 us. A one pulse is still high. */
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

uint8_t DHT11_ReadByte(void)
{
    uint8_t value = 0;

    DHT11_ReadByteChecked(&value);
    return value;
}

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

    for (index = 0; index < 5; index++)
    {
        if (DHT11_ReadByteChecked(&data[index]) != SUCCESS)
        {
            return ERROR;
        }
    }

    if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4])
    {
        return ERROR;
    }
    if (data[0] == 0 || data[0] > 100)
    {
        return ERROR;
    }

    *temp = data[2];
    *humi = data[0];
    return SUCCESS;
}
