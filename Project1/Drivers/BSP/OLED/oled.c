#include "oled.h"
#include "oled_font.h"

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

void OLED_ShowNum(uint8_t x,uint8_t y,uint32_t num)
{
	
	char str[12] = {0};
	sprintf(str,"%ld",(long)num);
	OLED_ShowString(x,y,(uint8_t *)str);
	
}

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
