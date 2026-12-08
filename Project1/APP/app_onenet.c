#include "app_onenet.h"
#include "./BSP/WIFI/esp8266_uart.h"
#include "./BSP/LED/led.h"
#include "user_config.h"
#include "cJSON.h"
#include <stdlib.h>

#define POST_TOPIC "$sys/" ONENET_PROID "/" ONENET_DEVICE_NAME "/thing/property/post"
#define REPLY_TOPIC POST_TOPIC "/reply"
#define SET_TOPIC "$sys/" ONENET_PROID "/" ONENET_DEVICE_NAME "/thing/property/set"
#define SET_REPLY_TOPIC SET_TOPIC "_reply"
#define LED_REPLY_COUNT 8

typedef struct
{
    char id[32];
    uint16_t code;
} LedReply;

static char command_response[UART_RX_BUF_SIZE];
static uint16_t command_length;
static char mqtt_stream[UART_RX_BUF_SIZE];
static uint16_t stream_length;
static char expected_id[16];
static int property_reply_code;
static uint32_t message_id;
static LedReply led_replies[LED_REPLY_COUNT];
static uint8_t reply_head;
static uint8_t reply_count;
static uint8_t led_report_pending;

static void DispatchMessage(char *topic, char *json)
{
    cJSON *root = cJSON_ParseWithOpts(json, NULL, 1);
    cJSON *id;
    cJSON *code;
    cJSON *params;
    cJSON *led;
    LedReply *reply;
    size_t id_length;

    if (root == NULL)
    {
        printf("[MQTT FAIL] Invalid JSON message\r\n");
        return;
    }
    id = cJSON_GetObjectItem(root, "id");
    if (strcmp(topic, REPLY_TOPIC) == 0)
    {
        code = cJSON_GetObjectItem(root, "code");
        if (id != NULL && id->type == cJSON_String &&
            strcmp(id->valuestring, expected_id) == 0 &&
            code != NULL && code->type == cJSON_Number)
        {
            property_reply_code = code->valueint;
            printf("[CLOUD REPLY] id=%s code=%d\r\n", expected_id, property_reply_code);
        }
    }
    else if (strcmp(topic, SET_TOPIC) == 0)
    {
        if (id == NULL || id->type != cJSON_String)
        {
            cJSON_Delete(root);
            return;
        }
        id_length = strlen(id->valuestring);
        if (id_length == 0 || id_length >= sizeof(led_replies[0].id) ||
            strspn(id->valuestring, "0123456789") != id_length)
        {
            printf("[LED FAIL] Invalid command ID\r\n");
            cJSON_Delete(root);
            return;
        }
        if (reply_count == LED_REPLY_COUNT)
        {
            printf("[LED FAIL] Command queue full\r\n");
            cJSON_Delete(root);
            return;
        }
        reply = &led_replies[(reply_head + reply_count) % LED_REPLY_COUNT];
        strcpy(reply->id, id->valuestring);
        reply->code = 400;
        params = cJSON_GetObjectItem(root, "params");
        led = NULL;
        if (params != NULL && params->type == cJSON_Object)
        {
            led = cJSON_GetObjectItem(params, "LED");
        }
        if (led != NULL)
        {
            if (led->type == cJSON_True)
            {
                LED_On();
                reply->code = 200;
            }
            else if (led->type == cJSON_False)
            {
                LED_Off();
                reply->code = 200;
            }
        }
        reply_count++;
        if (reply->code == 200)
        {
            led_report_pending = 1;
            printf("[LED APPLIED] id=%s LED=%u PC13=%u\r\n", reply->id,
                   (unsigned int)led_state,
                   (unsigned int)HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13));
        }
    }
    cJSON_Delete(root);
}

/* Retain partial frames across UART chunks and across AT transactions. */
static void ProcessMqttFrames(void)
{
    const char prefix[] = "+MQTTSUBRECV:0,\"";
    char *frame;
    char *topic;
    char *topic_end;
    char *length_start;
    char *length_end;
    char *json;
    char saved;
    unsigned long data_length;
    uint16_t offset;
    uint16_t consumed;
    uint16_t keep;

    while (stream_length != 0)
    {
        frame = strstr(mqtt_stream, prefix);
        if (frame == NULL)
        {
            keep = sizeof(prefix) - 2;
            if (keep > stream_length)
            {
                keep = stream_length;
            }
            memmove(mqtt_stream, mqtt_stream + stream_length - keep, keep);
            stream_length = keep;
            mqtt_stream[stream_length] = '\0';
            return;
        }
        offset = (uint16_t)(frame - mqtt_stream);
        memmove(mqtt_stream, frame, stream_length - offset);
        stream_length -= offset;
        mqtt_stream[stream_length] = '\0';
        topic = mqtt_stream + sizeof(prefix) - 1;
        topic_end = strstr(topic, "\",");
        if (topic_end == NULL)
        {
            return;
        }
        length_start = topic_end + 2;
        data_length = strtoul(length_start, &length_end, 10);
        if (length_end == length_start || *length_end != ',')
        {
            return;
        }
        json = length_end + 1;
        offset = (uint16_t)(json - mqtt_stream);
        if (data_length > sizeof(mqtt_stream) - offset - 1)
        {
            printf("[MQTT FAIL] Frame exceeds receive buffer\r\n");
            stream_length = 0;
            mqtt_stream[0] = '\0';
            return;
        }
        if (stream_length - offset < data_length)
        {
            return;
        }
        saved = json[data_length];
        json[data_length] = '\0';
        *topic_end = '\0';
        DispatchMessage(topic, json);
        json[data_length] = saved;
        consumed = (uint16_t)(offset + data_length);
        memmove(mqtt_stream, mqtt_stream + consumed, stream_length - consumed);
        stream_length -= consumed;
        mqtt_stream[stream_length] = '\0';
    }
}

static void PumpInput(void)
{
    uint8_t chunk[128];
    uint16_t count;
    uint16_t copied;

    while ((count = ESP8266_UART_RX_Read(chunk, sizeof(chunk))) != 0)
    {
        copied = sizeof(command_response) - command_length - 1;
        if (copied > count)
        {
            copied = count;
        }
        memcpy(command_response + command_length, chunk, copied);
        command_length += copied;
        command_response[command_length] = '\0';

        if (stream_length + count >= sizeof(mqtt_stream))
        {
            printf("[MQTT FAIL] Receive stream overflow\r\n");
            stream_length = 0;
        }
        memcpy(mqtt_stream + stream_length, chunk, count);
        stream_length += count;
        mqtt_stream[stream_length] = '\0';
        ProcessMqttFrames();
    }
}

uint8_t AppOneNet_Command(char *command, uint32_t timeout_ms)
{
    uint32_t started;
    uint8_t result = ERROR;

    PumpInput();
    command_length = 0;
    command_response[0] = '\0';
    if (strncmp(command, "AT+CWJAP=", 9) == 0 ||
        strncmp(command, "AT+MQTTUSERCFG=", 15) == 0)
    {
        printf("\r\n[TX] Send credentials from user_config.h\r\n");
    }
    else
    {
        printf("\r\n[TX] %s\r\n", command);
    }
    ESP8266_UART_Printf("%s\r\n", command);
    started = HAL_GetTick();
    while ((uint32_t)(HAL_GetTick() - started) < timeout_ms)
    {
        PumpInput();
        if (strstr(command_response, "\r\nOK\r\n") != NULL)
        {
            result = SUCCESS;
            break;
        }
        if (strstr(command_response, "\r\nERROR\r\n") != NULL ||
            strstr(command_response, "\r\nFAIL\r\n") != NULL)
        {
            break;
        }
        delay_ms(1);
    }
    printf("[RX]\r\n%s\r\n", command_response);
    return result;
}

/* Encode a JSON string as an AT quoted argument, with a bounded command size. */
static uint8_t PublishJson(const char *topic, const char *json)
{
    char command[256];
    int used = snprintf(command, sizeof(command), "AT+MQTTPUB=0,\"%s\",\"", topic);

    if (used < 0 || used >= sizeof(command))
    {
        return ERROR;
    }
    while (*json != '\0')
    {
        if (used + 8 >= sizeof(command))
        {
            printf("[CLOUD FAIL] AT publish command is too long\r\n");
            return ERROR;
        }
        if (*json == '"' || *json == ',' || *json == '\\')
        {
            command[used++] = '\\';
        }
        command[used++] = *json++;
    }
    strcpy(command + used, "\",1,0");
    return AppOneNet_Command(command, 5000);
}

uint8_t AppOneNet_Subscribe(void)
{
    if (AppOneNet_Command("AT+MQTTSUB=0,\"" REPLY_TOPIC "\",1", 5000) != SUCCESS)
    {
        return ERROR;
    }
    return AppOneNet_Command("AT+MQTTSUB=0,\"" SET_TOPIC "\",1", 5000);
}

uint8_t AppOneNet_Publish(const EnvironmentReading *reading)
{
    char dht_fields[64] = "";
    char light_fields[40] = "";
    char json[192];
    uint32_t started;

    if (reading != NULL && reading->dht_valid)
    {
        snprintf(dht_fields, sizeof(dht_fields),
                 ",\"Temp\":{\"value\":%u},\"Humi\":{\"value\":%u}",
                 (unsigned int)reading->temperature, (unsigned int)reading->humidity);
    }
    if (reading != NULL && reading->light_valid)
    {
        snprintf(light_fields, sizeof(light_fields), ",\"Light\":{\"value\":%u}",
                 (unsigned int)reading->light);
    }
    message_id++;
    snprintf(expected_id, sizeof(expected_id), "%lu", (unsigned long)message_id);
    snprintf(json, sizeof(json),
             "{\"id\":\"%s\",\"version\":\"1.0\",\"params\":{\"LED\":{\"value\":%s}%s%s}}",
             expected_id, led_state ? "true" : "false", dht_fields, light_fields);
    property_reply_code = 0;
    PublishJson(POST_TOPIC, json);
    started = HAL_GetTick();
    while (property_reply_code == 0 && (uint32_t)(HAL_GetTick() - started) < 10000)
    {
        PumpInput();
        delay_ms(1);
    }
    if (property_reply_code == 200)
    {
        printf("[CLOUD PASS] OneNET accepted id=%s %s\r\n", expected_id, json);
        return SUCCESS;
    }
    printf("[CLOUD FAIL] id=%s code=%d\r\n", expected_id, property_reply_code);
    return ERROR;
}

void AppOneNet_Service(void)
{
    char json[96];
    LedReply *reply;

    PumpInput();
    if (reply_count != 0)
    {
        reply = &led_replies[reply_head];
        snprintf(json, sizeof(json), "{\"id\":\"%s\",\"code\":%u,\"msg\":\"%s\"}",
                 reply->id, (unsigned int)reply->code,
                 reply->code == 200 ? "success" : "invalid LED value");
        if (PublishJson(SET_REPLY_TOPIC, json) == SUCCESS)
        {
            printf("[LED ACK] id=%s code=%u\r\n", reply->id, (unsigned int)reply->code);
            reply_head = (reply_head + 1) % LED_REPLY_COUNT;
            reply_count--;
        }
    }
    if (reply_count == 0 && led_report_pending)
    {
        led_report_pending = 0;
        if (AppOneNet_Publish(NULL) != SUCCESS)
        {
            led_report_pending = 1;
        }
    }
}
