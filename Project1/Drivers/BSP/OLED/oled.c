/*
 * 历史 OLED 显示驱动，未用于当前 Project1 物联网演示。
 * 屏幕按八像素高的一页写入：8×16 字符要分上下两页发送；字形数据来自 oled_font.h。
 */
#include "oled.h"
#include "oled_font.h"

/* 初始化 I2C，再发关闭显示、扫描方向、电荷泵和开启显示等控制命令。 */
void OLED_Init(void)
{
		I2C_Init();
	
		uint8_t cmd_bytes[]={
			0xAE, 
			0xA1, 
			0xC8, 
			0x8D,
			0x14, 
			0xAF  
		};
		
		HAL_I2C_Mem_Write(
			&g_i2c_handle, 
			DEV_ADDRESS,   
			CMD_MODE,      
		  I2C_MEMADD_SIZE_8BIT,
			cmd_bytes,
			6,
			1000
		);
}


/* page 是八像素高的页号，col 是像素列；将列地址拆成高低两部分写入控制器。 */
void OLED_SetPointer(uint8_t page,uint8_t col)
{

	uint8_t cmd_bytes[]={
		0x20,
		0x02, 
		0xB0 | page, 
		0x0F & col , 
		0x10 | (col >> 4) 
	};
	
	HAL_I2C_Mem_Write(
		&g_i2c_handle,
		DEV_ADDRESS,
		CMD_MODE,
		I2C_MEMADD_SIZE_8BIT,
		cmd_bytes,
		5,
	  1000
	);
}

const uint8_t clear_bytes[128]={0};


/* 对八页分别写入 128 个零字节，使屏幕像素全部熄灭。 */
void OLED_Clear(void)
{
	
	for(uint8_t i=0;i<8;i++)
	{

		OLED_SetPointer(i,0);

		HAL_I2C_Mem_Write(
			&g_i2c_handle,
			DEV_ADDRESS,
			DATA_MODE,
			I2C_MEMADD_SIZE_8BIT,
			(uint8_t *)clear_bytes,
			128,
			1000
		);
	}
}

/* 写入八个全 1 字节，形成一块亮点区域，供旧示例验证显示链路。 */
void OLED_ShowTest(void)
{
	
	OLED_Clear();
	
	uint8_t fk[]={
		0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF
	};
	
	OLED_SetPointer(0,0);
	
	HAL_I2C_Mem_Write(
			&g_i2c_handle,
			DEV_ADDRESS,
			DATA_MODE,
			I2C_MEMADD_SIZE_8BIT,
			(uint8_t *)fk,
			8,
			1000
		);
}

/* 固定测试字模的上半段与下半段分别写入相邻两页。 */
void OLED_ShowTestChar(uint8_t x,uint8_t y)
{

	OLED_Clear();

	uint8_t chars[]={
		0xC0,0x30,0x08,0x08,0x08,0x38,0x00,0x00,
		0x07,0x18,0x20,0x20,0x22,0x1E,0x02,0x00
	};
	
	
	OLED_SetPointer(2*y,8*x);
	HAL_I2C_Mem_Write(
		&g_i2c_handle,  
		DEV_ADDRESS,    
		DATA_MODE,      
		I2C_MEMADD_SIZE_8BIT,  
		chars,          
		8,              
		1000            
	);
	
	OLED_SetPointer(2*y+1,8*x);
	HAL_I2C_Mem_Write(
		&g_i2c_handle,  
		DEV_ADDRESS,    
		DATA_MODE,      
		I2C_MEMADD_SIZE_8BIT,  
		chars+8,          
		8,              
		1000            
	);
}

/* x 为 8 像素宽字符列，y 为 16 像素高字符行；仅使用字库中覆盖的 ASCII 字符。 */
void OLED_ShowString(uint8_t x,uint8_t y,uint8_t * str)
{
	OLED_SetPointer(2*y,8*x);

	for(uint8_t i=0;str[i]!=0 && i<16-x;i++)
	{
		HAL_I2C_Mem_Write(
			&g_i2c_handle,  
			DEV_ADDRESS,   
			DATA_MODE,      
			I2C_MEMADD_SIZE_8BIT,  
			(uint8_t *)ascii_chars[str[i]-32],          
			8,              
			1000            
		);
	}
	
	OLED_SetPointer(2*y+1,8*x);
	for(uint8_t i=0;str[i]!=0 && i<16-x;i++)
	{
		HAL_I2C_Mem_Write(
			&g_i2c_handle,  
			DEV_ADDRESS,    
			DATA_MODE,      
			I2C_MEMADD_SIZE_8BIT,  
			(uint8_t *)ascii_chars[str[i]-32]+8,          
			8,              
			1000            
		);
	}
	
}

/* 把无符号整数转成文本，再复用字符串显示函数。 */
void OLED_ShowNum(uint8_t x,uint8_t y,uint32_t num)
{
	
	char str[12] = {0};
	sprintf(str,"%ld",(long)num);
	OLED_ShowString(x,y,(uint8_t *)str);
	
}

/* index 对应自定义中文字模序号；16×16 汉字分两页，每页发送 16 字节。 */
void OLED_ShowChinese(uint8_t x,uint8_t y,uint8_t index)
{

	OLED_SetPointer(2*y,16*x);
	HAL_I2C_Mem_Write(
			&g_i2c_handle,  
			DEV_ADDRESS,    
			DATA_MODE,      
			I2C_MEMADD_SIZE_8BIT,  
			(uint8_t *)chinese_chars[index],  
			16,              
			1000            
  );
	
	OLED_SetPointer(2*y+1,16*x);
	HAL_I2C_Mem_Write(
			&g_i2c_handle,  
			DEV_ADDRESS,    
			DATA_MODE,      
			I2C_MEMADD_SIZE_8BIT,  
			(uint8_t *)chinese_chars[index]+16,  
			16,              
			1000            
  );
}


/* 连续向四页各写 32 字节，显示字库中的 32×32 点阵图片。 */
void OLED_ShowBMP_DZ(uint8_t col,uint8_t page)
{
	
	for(uint8_t i=0;i<4;i++)
	{
		
		OLED_SetPointer(page+i,col);
		HAL_I2C_Mem_Write(
			&g_i2c_handle,  
			DEV_ADDRESS,    
			DATA_MODE,      
			I2C_MEMADD_SIZE_8BIT,  
			(uint8_t *)bmp_dz[i],  
			32,              
			1000            
		);
	}
	
}
