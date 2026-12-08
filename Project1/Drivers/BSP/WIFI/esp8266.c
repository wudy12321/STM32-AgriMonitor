#include "esp8266.h"
#include "cJSON.h"

uint8_t ESP8266_HW_Reset(void)
{
	ESP8266_RST(0);
	delay_ms(100);
	ESP8266_RST(1);
	delay_ms(500);
	return ESP8266_UART_Send_AT_Cmd("AT","OK",1,500);
}

void ESP8266_HW_Init(void)
{

	__HAL_RCC_GPIOB_CLK_ENABLE();
	GPIO_InitTypeDef gpio_struct;
	gpio_struct.Pin = ESP8266_RST_PIN;
	gpio_struct.Mode = GPIO_MODE_OUTPUT_PP;
	gpio_struct.Pull = GPIO_NOPULL;
	gpio_struct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(ESP8266_RST_PORT,&gpio_struct);
}

uint8_t ESP8266_Config(void)
{
		while(ESP8266_HW_Reset()){
			delay_ms(500);
			printf("esp8266_hw_reset...\r\n");
		}
		printf("esp8266_hw_reset success\r\n");
		
		delay_ms(500);
		while(ESP8266_UART_Send_AT_Cmd("AT+CWMODE=1","OK",1,500)){
			delay_ms(500);
			printf("AT+CWMODE=1...\r\n");
		}
		printf("AT+CWMODE=1 success\r\n");
		
		while(ESP8266_UART_Send_AT_Cmd("AT+RST","OK",1,500)){
			delay_ms(500);
			printf("AT+RST...\r\n");
		}
		printf("AT+RST success\r\n");
		
		delay_ms(1000);
		while(ESP8266_UART_Send_AT_Cmd("ATE0","OK",1,500)){
			delay_ms(500);
			printf("ATE0...\r\n");
		}
		printf("ATE0 success\r\n");

		delay_ms(1000);
		while(ESP8266_UART_Send_AT_Cmd("AT+CWDHCP=1,1","OK",1,500)){
			delay_ms(500);
			printf("AT+CWDHCP=1,1...\r\n");
		}
		printf("AT+CWDHCP=1,1 success\r\n");
		
		delay_ms(1000);
		char cmd[64];
		
		sprintf(cmd,"AT+CWJAP=\"%s\",\"%s\"",WIFI_SSID,WIFI_PWD);
		while(ESP8266_UART_Send_AT_Cmd(cmd,"GOT IP",1,5000)){
			delay_ms(500);
			printf("AT+CWJAP...\r\n");
		}
		printf("AT+CWJAP success...\r\n");
		
		delay_ms(1000);
		while(ESP8266_UART_Send_AT_Cmd("AT+CIFSR","CIFSR",1,1000)){
			delay_ms(500);
			printf("AT+CIFSR...\r\n");
		}
		
		printf("%s\r\n",ESP8266_UART_RX_Get_Frame());
    printf("AT+CIFSR success\r\n");
		
		ESP8266_UART_RX_BUF_Reset();
		
		return SUCCESS;
}

uint8_t ESP8266_Init(void)
{
	ESP8266_UART_Init();
	ESP8266_HW_Init();
	ESP8266_Config();
	return SUCCESS;
}

void ESP8266_AccessWebSite(void)
{
	ESP8266_Enter_Unvarnished();
	ESP8266_Parse_Result();
	ESP8266_Exit_Unvarnished();
}


void ESP8266_Enter_Unvarnished(void)
{

	while(ESP8266_UART_Send_AT_Cmd("AT+CIPMODE=1","OK",1,1000)){
		delay_ms(500);
		printf("AT+CIPMODE=1...\r\n");
	}
	printf("AT+CIPMODE=1 success...\r\n");
	
	while(ESP8266_UART_Send_AT_Cmd(
		"AT+CIPSTART=\"TCP\",\"restapi.amap.com\",80","OK",1,1000
	)){
		delay_ms(500);
		printf("AT+CIPSTART...\r\n");
	}
	printf("AT+CIPSTART success\r\n");
	

	while(ESP8266_UART_Send_AT_Cmd("AT+CIPSEND",">",1,1000)){
		delay_ms(500);
		printf("AT+CIPSEND...\r\n");
	}
	printf("AT+CIPSEND success\r\n");
	

	char cmd[512];
	sprintf(cmd,"%s\r\n%s\r\n%s\r\n",
            "GET /v3/weather/weatherInfo?city=110000&key=" WEATHER_API_KEY "&extensions=base HTTP/1.1",
            "Host:restapi.amap.com",
            "Connection:close");
	while(ESP8266_UART_Send_AT_Cmd(cmd,"status",5000,500)){
		delay_ms(500);
		printf("GET /v3/weather...\r\n");
	}
	printf("GET /v3/weather success\r\n");
}

void ESP8266_Exit_Unvarnished(void)
{
	ESP8266_UART_Printf("%s","+++");
}

void ESP8266_Parse_Result(void)
{
	uint8_t * res_buf = malloc(1024);
	if(res_buf==NULL)
	{
		printf("空间分配失败!\r\n");
		return;
	}
	
	printf("空间分配成功!\r\n");
	
  memcpy(res_buf,ESP8266_UART_RX_Get_Frame(),1024);
  printf("复制结果:%s\r\n",res_buf);

  parse_amap_weather_simple(res_buf);

  free(res_buf);
  res_buf = NULL;
}

uint16_t res_idx = 1024;

uint16_t find_http_body_start(uint8_t * buf,uint16_t len)
{
		for(uint16_t i = 0; i < len - 4; i++)
    {
        if(buf[i]==0x0D && buf[i+1]==0x0A && buf[i+2]==0x0D && buf[i+3]==0x0A)
        {
            return i + 4;
        }
    }
    return 0xFFFF;
}

int16_t json_get_string(char * json,char * key,char * out,uint16_t out_len)
{
		char tmp[64];
    snprintf(tmp,sizeof(tmp),"\"%s\":\"",key);
    char *p = strstr(json, tmp);
    if(p == NULL)
        return -1;
    p += strlen(tmp);
    uint16_t i = 0;
    while(*p != '"' && *p != '\0' && i < (out_len-1))
    {
        out[i++] = *p++;
    }
    out[i] = '\0';
    return 0;
}


void parse_amap_weather_simple(uint8_t * buf)
{
		printf("准备查找分隔符\r\n");
    uint16_t offset = find_http_body_start(buf, res_idx);
    if(offset == 0xFFFF)
    {
        printf("分隔符查找失败\r\n");
        return;
    }
    
    printf("分隔符查找成功\r\n");
    char *json = (char *)&buf[offset]; //buf+offset
    printf("获取json部分数据:%s\r\n",json);

    char city[32] = {0};
    char weather[32] = {0};
    char temp[16] = {0};
    char wind_dir[32] = {0};
    char humidity[16] = {0};

    if( json_get_string(json, "city", city, sizeof(city)) !=0 ) return;
    if( json_get_string(json, "weather", weather, sizeof(weather)) !=0 ) return;
    if( json_get_string(json, "temperature", temp, sizeof(temp)) !=0 ) return;
    if( json_get_string(json, "winddirection", wind_dir, sizeof(wind_dir)) !=0 ) return;
    if( json_get_string(json, "humidity", humidity, sizeof(humidity)) !=0 ) return;

    printf("====天气信息====\r\n");
    printf("城市：%s\r\n",city);
    printf("天气：%s\r\n",weather);
    printf("温度：%s ℃\r\n",temp);
    printf("风向：%s\r\n",wind_dir);
    printf("湿度：%s %% \r\n",humidity);
}


// Decode +IPD payloads across UART fragments, omitting modem notifications.
typedef struct
{
    uint8_t prefix;
    uint8_t reading_length;
    uint32_t length;
    uint32_t remaining;
    uint16_t used;
    char http[2048];
} WeatherResponse;

static uint8_t Weather_Append(WeatherResponse *response,const uint8_t *bytes,uint16_t count)
{
    static const char prefix[] = "+IPD,";
    uint16_t i;
    for(i=0;i<count;i++)
    {
        uint8_t value = bytes[i];
        if(response->remaining)
        {
            if(response->used >= sizeof(response->http)-1) return ERROR;
            response->http[response->used++] = value;
            response->http[response->used] = '\0';
            response->remaining--;
        }
        else if(response->reading_length)
        {
            if(value >= '0' && value <= '9')
            {
                response->length = response->length*10 + value-'0';
                if(response->length > 65535) return ERROR;
            }
            else if(value == ':')
            {
                response->remaining = response->length;
                response->reading_length = 0;
                response->length = 0;
            }
            else return ERROR;
        }
        else
        {
            if(value == prefix[response->prefix]) response->prefix++;
            else response->prefix = value == '+' ? 1 : 0;
            if(response->prefix == sizeof(prefix)-1)
            {
                response->reading_length = 1;
                response->prefix = 0;
            }
        }
    }
    return SUCCESS;
}

static uint8_t Weather_ParseValue(cJSON *object,const char *name,long minimum,long maximum,long *out)
{
    cJSON *item = cJSON_GetObjectItem(object,name);
    char *end;
    long value;
    if(item == NULL || item->type != cJSON_String || item->valuestring == NULL) return ERROR;
    value = strtol(item->valuestring,&end,10);
    if(end == item->valuestring || *end != '\0' || value < minimum || value > maximum) return ERROR;
    *out = value;
    return SUCCESS;
}

uint8_t ESP8266_FetchWeather(int16_t *temperature,uint8_t *humidity)
{
    static WeatherResponse response;
    uint8_t bytes[256];
    char request[512];
    char command[32];
    uint8_t result = ERROR;
    uint16_t attempt;
    int request_length;

    memset(&response,0,sizeof(response));
    printf("Gaode weather: requesting...\r\n");
    if(ESP8266_UART_Send_AT_Cmd("AT+CIPMODE=0","OK",1,1000)!=SUCCESS) return ERROR;
    if(ESP8266_UART_Send_AT_Cmd("AT+CIPMUX=0","OK",1,1000)!=SUCCESS) return ERROR;
    if(ESP8266_UART_Send_AT_Cmd("AT+CIPSTART=\"TCP\",\"restapi.amap.com\",80","OK",1,30000)!=SUCCESS)
    {
        printf("Gaode weather: TCP connection failed\r\n");
        goto cleanup;
    }
    request_length = snprintf(request,sizeof(request),
        "GET /v3/weather/weatherInfo?city=110000&key=" WEATHER_API_KEY "&extensions=base HTTP/1.1" "\r\n"
        "Host: restapi.amap.com\r\nConnection: close\r\n\r\n");
    if(request_length < 0 || request_length >= sizeof(request)) goto cleanup;
    snprintf(command,sizeof(command),"AT+CIPSEND=%d",request_length);
    if(ESP8266_UART_Send_AT_Cmd(command,">",1,3000)!=SUCCESS) goto cleanup;
    ESP8266_UART_RX_BUF_Reset();
    ESP8266_UART_Printf("%s",request);

    for(attempt=0;attempt<1500;attempt++)
    {
        uint16_t count = ESP8266_UART_RX_Read(bytes,sizeof(bytes));
        char *body;
        cJSON *root;
        cJSON *status;
        cJSON *lives;
        cJSON *weather;
        long temp_value;
        long humidity_value;
        if(Weather_Append(&response,bytes,count)!=SUCCESS)
        {
            printf("Gaode weather: HTTP response exceeded buffer or invalid IPD\r\n");
            break;
        }
        body = strstr(response.http,"\r\n\r\n");
        if(body == NULL) {delay_ms(10);continue;}
        root = cJSON_Parse(body+4);
        if(root == NULL) {delay_ms(10);continue;}
        status = cJSON_GetObjectItem(root,"status");
        lives = cJSON_GetObjectItem(root,"lives");
        weather = cJSON_GetArrayItem(lives,0);
        if(status != NULL && status->type == cJSON_String && strcmp(status->valuestring,"1")==0 &&
           weather != NULL && Weather_ParseValue(weather,"temperature",-100,100,&temp_value)==SUCCESS &&
           Weather_ParseValue(weather,"humidity",0,100,&humidity_value)==SUCCESS)
        {
            *temperature = (int16_t)temp_value;
            *humidity = (uint8_t)humidity_value;
            printf("Gaode weather OK: temperature=%d C, humidity=%u %%\r\n",*temperature,*humidity);
            result = SUCCESS;
        }
        else
        {
            cJSON *info = cJSON_GetObjectItem(root,"info");
            printf("Gaode weather: invalid API response (%s)\r\n",
                   info != NULL && info->type == cJSON_String ? info->valuestring : "missing weather fields");
        }
        cJSON_Delete(root);
        break;
    }
cleanup:
    ESP8266_UART_Send_AT_Cmd("AT+CIPCLOSE",NULL,1,0);
    delay_ms(100);
    ESP8266_UART_RX_BUF_Reset();
    return result;
}
