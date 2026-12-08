/*
 * 历史课程 MQTT 实现，不是当前 Project1 使用的应用层。
 * 旧字段 Hum、Led、led 的大小写与当前 Humi、LED 不同，请勿直接用于当前物模型。
 * 旧版只等待 AT 指令结果；当前版本在 APP/app_onenet.c 中另行检查平台应答并处理分包。
 */
#include "onenet_mqtt.h"

//定义初始化方法
void ONENET_Init(void)
{
	//调用wifi初始化
	ESP8266_Init();
	//连接MQTT服务器
	ONENET_Connect();
}

//连接服务器
void ONENET_Connect(void)
{
	  //1.配置用户信息
	  char mqtt_config[256] = {0};
    //拼接指令字符串
    sprintf(mqtt_config,
            "AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"",
            ONENET_DEVICE_NAME,
            ONENET_PROID,
            ONENET_ACCESS_KEY
    );
    while(ESP8266_UART_Send_AT_Cmd(mqtt_config,"OK",10,500)){
        HAL_Delay(500);
        printf("AT+MQTTUSERCFG...\r\n");
    }
    printf("AT+MQTTUSERCFG success\r\n");
		
		//2.发起连接
		HAL_Delay(500);
    char mqtt_conn[128] = {0};
    sprintf(mqtt_conn,
            "AT+MQTTCONN=0,\"%s\",%d,1",
            ONENET_MQTT_TCP_SERVER,
            ONENET_MQTT_TCP_PORT);
    while(ESP8266_UART_Send_AT_Cmd(mqtt_conn,"OK",10,500)){
        HAL_Delay(500);
        printf("AT+MQTTCONN...\r\n");
    }
    printf("AT+MQTTCONN success\r\n");
		
}

//构建发布数据参数:json格式
void ONENET_Build_Pub_Params(char * buf,int16_t temp,uint8_t humi,uint8_t led)
{
		//定义字符数组，拼接字符串
		char text[48];
			
		strcpy(buf, "{\\\"id\\\":\\\"123\\\"\\,\\\"version\\\":\\\"1.0\\\"\\,\\\"params\\\":{");
			
		memset(text, 0, sizeof(text));
		sprintf(text, "\\\"Temp\\\":{\\\"value\\\":%d}\\,", temp);
		strcat(buf, text);

		memset(text, 0, sizeof(text));
		sprintf(text, "\\\"Hum\\\":{\\\"value\\\":%d}\\,", humi);
		strcat(buf, text);

		memset(text, 0, sizeof(text));
		sprintf(text, "\\\"Led\\\":{\\\"value\\\":%s}", led ? "true" : "false");
		strcat(buf, text);
		strcat(buf, "}}");
}

//发布
void ONENET_Pub(int16_t temp,uint8_t humi,uint8_t led)
{
    //拼接上报参数
    char mqtt_params[128] = {0};
    ONENET_Build_Pub_Params(mqtt_params,temp,humi,led);
    //printf("OneNET_MQTT_Publish:%s\r\n",mqtt_params);
    
    //拼接上报字符串
    char mqtt_publish[256] = {0};
    sprintf(mqtt_publish,
            "AT+MQTTPUB=0,\"$sys/%s/%s/thing/property/post\",\"%s\",1,0",
            ONENET_PROID,
            ONENET_DEVICE_NAME,
            mqtt_params
    );
    while(ESP8266_UART_Send_AT_Cmd(mqtt_publish,"OK",1,1000)){
        HAL_Delay(500);
        printf("AT+MQTTPUB...\r\n");
    }
    printf("AT+MQTTPUB success: %d %d %d\r\n",temp,humi,led);
}

//订阅
void ONENET_Sub(void)
{
    char mqtt_sub[256] = {0};
    sprintf(mqtt_sub, 
            "AT+MQTTSUB=0,\"$sys/%s/%s/thing/property/set\",1", 
            ONENET_PROID,
            ONENET_DEVICE_NAME
    );
    
    while(ESP8266_UART_Send_AT_Cmd(mqtt_sub, "OK",10,1000)){
        delay_ms(500);
        printf("AT+MQTTSUB....!\r\n");
    }     
    printf("AT+MQTTSUB success!\r\n");
}


//解析下发指令
//isUpdate:解析指令之后，是否更改了设备状态，用于oled屏幕的更新
void ONENET_Process_CMD(uint8_t * isUpdate)
{
	//获取读取到内容
    /* 下方是旧课程消息示意，不能当作当前设备参数或完整分包处理逻辑。 */
    //:+MQTTSUBRECV:0,"$sys/2Du4tk4f2G/Test1/thing/property/set",62,{"id":"1","version":"1.0","params":{"Alarm":false,"Led":true}}
    const char * buf = (const char *)ESP8266_UART_RX_Get_Frame();
    
    //判断内容是否是下发的指令,包含MQTTSUBRECV关键字
    if(buf==NULL || strstr(buf,"MQTTSUBRECV")== NULL )
    {
        return;
    }
    
    char * flag =  strstr(buf,"{");
    if(flag == NULL || strstr(flag+1,"}")==NULL)
    {
        return;
    }
    
    //将命令复制到临时数组，进行字符串解析
    char cmd[UART_RX_BUF_SIZE];
    memcpy(cmd,buf,UART_RX_BUF_SIZE);
    //重置接收缓冲区
		ESP8266_UART_RX_BUF_Reset();
    
    printf("OneNET_MQTT_Process_CMD:%s\r\n",cmd);

    //截取后面数据部分的json字符串
    char * str = strstr(cmd,"{");
    //如果为空，结束处理
    if(str == NULL)
    {
        return;
    }

    //使用json工具解析
    cJSON * root = cJSON_Parse(str);
    if(root==NULL)
    {
        printf("JSON解析失败:%s\r\n",cJSON_GetErrorPtr());
        cJSON_Delete(root);
        return;
    }

    //提取第一层子对象
    cJSON * params = cJSON_GetObjectItem(root,"params");
    if (params == NULL || params->type != cJSON_Object) 
    {
        printf("未找到 params 或类型错误\n");
        cJSON_Delete(root);
        return;
    }

    //从params中提取led数据
    cJSON * led = cJSON_GetObjectItem(params,"led");
    if(led != NULL )
    {
        //led为布尔值
        if (led->type == cJSON_True) {
            //开灯
            LED_On();
        }

        if (led->type == cJSON_False) {
            //关灯
            LED_Off();
        }
	   //如果修改了设备状态，则记录更新标记
	   *isUpdate = 1;
    }

    //下发指令解析完成
    printf("下发指令解析完成:%s\r\n",str);
    //释放结点
    cJSON_Delete(root);
}
