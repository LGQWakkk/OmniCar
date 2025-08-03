#include "lcd.h"

// TIM2 CH3 PWM 背光PWM
#define LCD_TIM_ARR 999
#define LCD_TIM TIM2 

void lcd_pwm_start(void)
{
    // LL_TIM_ClearFlag_UPDATE(LCD_TIM);
    LL_TIM_CC_EnableChannel(LCD_TIM, LL_TIM_CHANNEL_CH3);
    // LL_TIM_EnableAllOutputs(LCD_TIM);
    // LL_TIM_EnableCounter(LCD_TIM);
}

void lcd_pwm_stop(void)
{
    // LL_TIM_DisableCounter(LCD_TIM);
    // LL_TIM_DisableAllOutputs(LCD_TIM);
    LL_TIM_CC_DisableChannel(LCD_TIM, LL_TIM_CHANNEL_CH3);
}

void lcd_pwm_set(float norm)
{
	LL_TIM_OC_SetCompareCH3(LCD_TIM, (uint16_t)((norm)*(float)LCD_TIM_ARR));
}

void lcd_spi_write(uint8_t dat)
{	
	LCD_CS_LOW();
	HAL_SPI_Transmit(&LCD_SPI_HANDLE, &dat, 1, 1000);
	LCD_CS_HIGH();
}

// lcd 写入uint8_t数据
void lcd_write_data_u8(uint8_t dat)
{
	lcd_spi_write(dat);
}

// LCD 写入uint16_t数据
void lcd_write_data_u16(uint16_t dat)
{
	lcd_spi_write(dat>>8);
	lcd_spi_write(dat);
}

// lcd 写入uint8_t指令
void lcd_write_reg(uint8_t dat)
{
	LCD_DC_LOW();//写命令
	lcd_spi_write(dat);
	LCD_DC_HIGH();//写数据
}

/******************************************************************************
      函数说明：设置起始和结束地址
      入口数据：x1,x2 设置列的起始和结束地址
               y1,y2 设置行的起始和结束地址
      返回值：  无
******************************************************************************/
void lcd_set_address(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
	if(USE_HORIZONTAL==0){
		lcd_write_reg(0x2a);//列地址设置
		lcd_write_data_u16(x1+26);
		lcd_write_data_u16(x2+26);
		lcd_write_reg(0x2b);//行地址设置
		lcd_write_data_u16(y1+1);
		lcd_write_data_u16(y2+1);
		lcd_write_reg(0x2c);//储存器写
	}
	else if(USE_HORIZONTAL==1){
		lcd_write_reg(0x2a);//列地址设置
		lcd_write_data_u16(x1+26);
		lcd_write_data_u16(x2+26);
		lcd_write_reg(0x2b);//行地址设置
		lcd_write_data_u16(y1+1);
		lcd_write_data_u16(y2+1);
		lcd_write_reg(0x2c);//储存器写
	}
	else if(USE_HORIZONTAL==2){
		lcd_write_reg(0x2a);//列地址设置
		lcd_write_data_u16(x1+1);
		lcd_write_data_u16(x2+1);
		lcd_write_reg(0x2b);//行地址设置
		lcd_write_data_u16(y1+26);
		lcd_write_data_u16(y2+26);
		lcd_write_reg(0x2c);//储存器写
	}
	else{
		lcd_write_reg(0x2a);//列地址设置
		lcd_write_data_u16(x1+1);
		lcd_write_data_u16(x2+1);
		lcd_write_reg(0x2b);//行地址设置
		lcd_write_data_u16(y1+26);
		lcd_write_data_u16(y2+26);
		lcd_write_reg(0x2c);//储存器写
	}
}

void lcd_init(void)
{
	// LCD_CS_HIGH();
	// LCD_DC_HIGH();
	// LCD_RES_HIGH();

	LCD_RES_LOW();
	HAL_Delay(100);
	LCD_RES_HIGH();
	HAL_Delay(100);

	lcd_write_reg(0x11);     // Sleep out
	HAL_Delay(200);          // Delay

	lcd_write_reg(0xB1);     // Normal mode
	lcd_write_data_u8(0x05);
	lcd_write_data_u8(0x3C);
	lcd_write_data_u8(0x3C);
	lcd_write_reg(0xB2);     // Idle mode
	lcd_write_data_u8(0x05);
	lcd_write_data_u8(0x3C);
	lcd_write_data_u8(0x3C);
	lcd_write_reg(0xB3);     // Partial mode
	lcd_write_data_u8(0x05);
	lcd_write_data_u8(0x3C);
	lcd_write_data_u8(0x3C);
	lcd_write_data_u8(0x05);
	lcd_write_data_u8(0x3C);
	lcd_write_data_u8(0x3C);
	lcd_write_reg(0xB4);     //Dot inversion
	lcd_write_data_u8(0x03);   
	lcd_write_reg(0xC0);     //AVDD GVDD
	lcd_write_data_u8(0xAB);
	lcd_write_data_u8(0x0B);
	lcd_write_data_u8(0x04);
	lcd_write_reg(0xC1);     //VGH VGL
	lcd_write_data_u8(0xC5); //C0
	lcd_write_reg(0xC2);     //Normal Mode
	lcd_write_data_u8(0x0D);   
	lcd_write_data_u8(0x00);   
	lcd_write_reg(0xC3);     //Idle
	lcd_write_data_u8(0x8D);   
	lcd_write_data_u8(0x6A);   
	lcd_write_reg(0xC4);     //Partial+Full
	lcd_write_data_u8(0x8D);   
	lcd_write_data_u8(0xEE);   
	lcd_write_reg(0xC5);     //VCOM
	lcd_write_data_u8(0x0F);   
	lcd_write_reg(0xE0);     //positive gamma
	lcd_write_data_u8(0x07);   
	lcd_write_data_u8(0x0E);   
	lcd_write_data_u8(0x08);   
	lcd_write_data_u8(0x07);   
	lcd_write_data_u8(0x10);   
	lcd_write_data_u8(0x07);   
	lcd_write_data_u8(0x02);   
	lcd_write_data_u8(0x07);   
	lcd_write_data_u8(0x09);   
	lcd_write_data_u8(0x0F);   
	lcd_write_data_u8(0x25);   
	lcd_write_data_u8(0x36);   
	lcd_write_data_u8(0x00);   
	lcd_write_data_u8(0x08);   
	lcd_write_data_u8(0x04);   
	lcd_write_data_u8(0x10);   
	lcd_write_reg(0xE1);     //negative gamma
	lcd_write_data_u8(0x0A);   
	lcd_write_data_u8(0x0D);   
	lcd_write_data_u8(0x08);   
	lcd_write_data_u8(0x07);   
	lcd_write_data_u8(0x0F);   
	lcd_write_data_u8(0x07);   
	lcd_write_data_u8(0x02);   
	lcd_write_data_u8(0x07);   
	lcd_write_data_u8(0x09);   
	lcd_write_data_u8(0x0F);   
	lcd_write_data_u8(0x25);   
	lcd_write_data_u8(0x35);   
	lcd_write_data_u8(0x00);   
	lcd_write_data_u8(0x09);   
	lcd_write_data_u8(0x04);   
	lcd_write_data_u8(0x10);

	lcd_write_reg(0xFC);
	lcd_write_data_u8(0x80);

	lcd_write_reg(0x3A);
	lcd_write_data_u8(0x05);
	lcd_write_reg(0x36);

	if(USE_HORIZONTAL==0)lcd_write_data_u8(0x08);
	else if(USE_HORIZONTAL==1)lcd_write_data_u8(0xC8);
	else if(USE_HORIZONTAL==2)lcd_write_data_u8(0x78);
	else lcd_write_data_u8(0xA8);   

	lcd_write_reg(0x21);     	//Display inversion
	lcd_write_reg(0x29);     	//Display on
	HAL_Delay(100);

	// lcd_write_reg(0x2A);     //Set Column Address
	// lcd_write_data_u8(0x00);   
	// lcd_write_data_u8(0x1A); //26  
	// lcd_write_data_u8(0x00);   
	// lcd_write_data_u8(0x69); //105 
	// lcd_write_reg(0x2B);     //Set Page Address
	// lcd_write_data_u8(0x00);   
	// lcd_write_data_u8(0x01); //1
	// lcd_write_data_u8(0x00);   
	// lcd_write_data_u8(0xA0); //160
	// lcd_write_reg(0x2C); 
}
