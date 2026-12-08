/*
 * OneNET 通信主线：串口字节 → 拼出完整 MQTT 消息 → 解析 JSON → 执行 LED 指令。
 * AT 指令返回 OK 只说明模块接受了指令；属性上报还要等 OneNET 返回同一消息 ID 的 code=200。
 * 接收消息时先执行并排队应答，等当前 AT 事务结束后再发送，避免发送函数互相嵌套。
 */
#include "app_onenet.h"
#include "./BSP/WIFI/esp8266_uart.h"
#include "./BSP/LED/led.h"
#include "user_config.h"
#include "cJSON.h"
#include <stdlib.h>

/* 四个主题分别用于属性上报、接收上报结果、接收属性设置、回复设置结果；大小写要与平台一致。 */
#define POST_TOPIC "$sys/" ONENET_PROID "/" ONENET_DEVICE_NAME "/thing/property/post"
#define REPLY_TOPIC POST_TOPIC "/reply"
#define SET_TOPIC "$sys/" ONENET_PROID "/" ONENET_DEVICE_NAME "/thing/property/set"
#define SET_REPLY_TOPIC SET_TOPIC "_reply"
/* 最多暂存八条 LED 指令的执行应答；这是内存队列，不是离线数据缓存。 */
#define LED_REPLY_COUNT 8

/* 回复时必须原样带回指令 id，平台才能把执行结果与发出的那次指令对应起来。 */
typedef struct
{
    char id[32];
    uint16_t code;
} LedReply;

/* command_response 供当前 AT 指令查找 OK/ERROR；mqtt_stream 独立保存 MQTT 分包。 */
static char command_response[UART_RX_BUF_SIZE];
static uint16_t command_length;
static char mqtt_stream[UART_RX_BUF_SIZE];
static uint16_t stream_length;
/* expected_id 是当前等待的上报编号；property_reply_code 为 0 表示尚未收到匹配应答。 */
static char expected_id[16];
static int property_reply_code;
static uint32_t message_id;
/* 环形队列：reply_head 指向最早的应答，reply_count 表示待发数量。 */
static LedReply led_replies[LED_REPLY_COUNT];
static uint8_t reply_head;
static uint8_t reply_count;
/* 成功改灯后置 1，提醒主循环再上报一次实际 LED 状态。 */
static uint8_t led_report_pending;

/* 处理一条已收全的 JSON 消息；本函数只接收和执行，不直接发送新的 AT 指令。 */
static void DispatchMessage(char *topic, char *json)
{
    /* 最后一个参数为 1：JSON 结束后应是字符串结尾，避免把尾部杂项当作合法消息。 */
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
    /* 只认当前 expected_id 对应的上报结果，忽略较早消息的迟到应答。 */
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
        /* 当前实现接受长度受限的纯数字字符串 ID，便于安全地放入后续应答 JSON。 */
        id_length = strlen(id->valuestring);
        if (id_length == 0 || id_length >= sizeof(led_replies[0].id) ||
            strspn(id->valuestring, "0123456789") != id_length)
        {
            printf("[LED FAIL] Invalid command ID\r\n");
            cJSON_Delete(root);
            return;
        }
        /* 队列满时不执行新指令，避免出现灯已改变却无位置保存应答的情况。 */
        if (reply_count == LED_REPLY_COUNT)
        {
            printf("[LED FAIL] Command queue full\r\n");
            cJSON_Delete(root);
            return;
        }
        /* 新应答排到队尾；先按参数错误 400 保存，确认 LED 是布尔值后再改为 200。 */
        reply = &led_replies[(reply_head + reply_count) % LED_REPLY_COUNT];
        strcpy(reply->id, id->valuestring);
        reply->code = 400;
        params = cJSON_GetObjectItem(root, "params");
        led = NULL;
        if (params != NULL && params->type == cJSON_Object)
        {
            led = cJSON_GetObjectItem(params, "LED");
        }
        /* 只接受 JSON 的 true/false；字符串 "true" 和数字 1 都不会在这里当成开灯。 */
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
    /* cJSON 解析时申请了堆内存，每条消息处理完都要释放，防止长期运行耗尽内存。 */
    cJSON_Delete(root);
}

/* 串口一次可能只收到半条消息，也可能带着多条消息；未收全的内容留到下次继续拼。 */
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
            /* 没找到完整前缀时保留末尾少量字节，前缀可能恰好被两次串口接收拆开。 */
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
        /* 模块格式：+MQTTSUBRECV:0,"主题",长度,JSON；长度是后面载荷的字节数。 */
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
        /* 载荷尚未收齐就返回，不能把半条 JSON 提前交给 cJSON。 */
        if (stream_length - offset < data_length)
        {
            return;
        }
        /* 临时补字符串结束符，解析后恢复边界字节，避免破坏紧跟着的下一条消息。 */
        saved = json[data_length];
        json[data_length] = '\0';
        *topic_end = '\0';
        DispatchMessage(topic, json);
        json[data_length] = saved;
        /* 删除本条已处理的数据，把剩下的前移，继续尝试解析下一条。 */
        consumed = (uint16_t)(offset + data_length);
        memmove(mqtt_stream, mqtt_stream + consumed, stream_length - consumed);
        stream_length -= consumed;
        mqtt_stream[stream_length] = '\0';
    }
}

/* 从中断接收缓冲取数据。AT 等待期间也调用它，因此等待 OK 时仍能接收并执行 LED 指令。 */
static void PumpInput(void)
{
    uint8_t chunk[128];
    uint16_t count;
    uint16_t copied;

    while ((count = ESP8266_UART_RX_Read(chunk, sizeof(chunk))) != 0)
    {
        /* AT 应答按容量截取；独立的 MQTT 流仍接收本次完整字节块，二者用途不同。 */
        copied = sizeof(command_response) - command_length - 1;
        if (copied > count)
        {
            copied = count;
        }
        memcpy(command_response + command_length, chunk, copied);
        command_length += copied;
        command_response[command_length] = '\0';

        /* MQTT 累计数据超出容量时丢弃旧积压，避免继续写出数组边界。 */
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

/* 同步发送一条 AT 指令。超时或收到 ERROR/FAIL 都返回 ERROR，由调用方决定是否重试。 */
uint8_t AppOneNet_Command(char *command, uint32_t timeout_ms)
{
    uint32_t started;
    uint8_t result = ERROR;

    /* 清当前 AT 应答前先处理已到达的数据；MQTT 拼包缓冲不会随本次 AT 事务清空。 */
    PumpInput();
    command_length = 0;
    command_response[0] = '\0';
    /* 日志不打印 Wi-Fi 密码和 MQTT Token；普通查询指令仍打印，方便定位问题。 */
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
    /* 用 HAL 的毫秒计数判断超时，等待中持续收串口，而不是整段死等。 */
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

/* JSON 要放进 AT 指令的双引号参数中，需转义特殊字符，并检查命令缓冲区是否放得下。 */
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
        /* 引号、逗号和反斜杠对 AT 参数有特殊含义，在它们前面补反斜杠。 */
        if (*json == '"' || *json == ',' || *json == '\\')
        {
            command[used++] = '\\';
        }
        command[used++] = *json++;
    }
    /* 结束 JSON 参数，后面的 1、0 分别表示 QoS 1 和不保留消息。 */
    strcpy(command + used, "\",1,0");
    return AppOneNet_Command(command, 5000);
}

/* 先订阅属性上报应答，再订阅云端属性设置，两者都成功才算应用接入完成。 */
uint8_t AppOneNet_Subscribe(void)
{
    if (AppOneNet_Command("AT+MQTTSUB=0,\"" REPLY_TOPIC "\",1", 5000) != SUCCESS)
    {
        return ERROR;
    }
    return AppOneNet_Command("AT+MQTTSUB=0,\"" SET_TOPIC "\",1", 5000);
}

/* 按物模型拼装上报 JSON；传感器失败时省略其字段，LED 状态始终包含。 */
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
    /* 每次上报使用新编号；后续只等待这个编号的应答，避免把“发出”误判成“入云成功”。 */
    message_id++;
    snprintf(expected_id, sizeof(expected_id), "%lu", (unsigned long)message_id);
    snprintf(json, sizeof(json),
             "{\"id\":\"%s\",\"version\":\"1.0\",\"params\":{\"LED\":{\"value\":%s}%s%s}}",
             expected_id, led_state ? "true" : "false", dht_fields, light_fields);
    /* 发出前清上次结果，之后等待最多十秒；期间继续接收 MQTT 消息。 */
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

/* 主循环调用的收尾工作：先发指令执行应答，再上报 LED 状态，保持发送过程顺序清楚。 */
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
        /* 只有模块返回发送成功才移除队首，否则下次 Service 继续尝试。 */
        if (PublishJson(SET_REPLY_TOPIC, json) == SUCCESS)
        {
            printf("[LED ACK] id=%s code=%u\r\n", reply->id, (unsigned int)reply->code);
            reply_head = (reply_head + 1) % LED_REPLY_COUNT;
            reply_count--;
        }
    }
    /* 先清标志再上报：上报等待中若来了新指令，新置起的标志不会被覆盖掉。 */
    if (reply_count == 0 && led_report_pending)
    {
        led_report_pending = 0;
        if (AppOneNet_Publish(NULL) != SUCCESS)
        {
            led_report_pending = 1;
        }
    }
}
