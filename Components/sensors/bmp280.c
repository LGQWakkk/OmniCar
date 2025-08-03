#include "bmp280.h"

bmp280_param_t bmp280_param; // 校准参数定义
BMP280_S32_t t_fine;		 // 用于计算补偿

uint8_t bmp280_read_byte(uint8_t reg)
{
	uint8_t data;
	HAL_I2C_Mem_Read(&STM32_BMP280_I2C_HANDLE, BMP280_ADDRESS, reg, I2C_MEMADD_SIZE_8BIT, &data, 1, 1000);
	return data;
}

void bmp280_write_byte(uint8_t reg,uint8_t data)
{
    HAL_I2C_Mem_Write(&STM32_BMP280_I2C_HANDLE, BMP280_ADDRESS, reg, I2C_MEMADD_SIZE_8BIT, &data, 1, 1000);
}

// 获取ID寄存器内容
uint8_t bmp280_read_id(void)
{
	return bmp280_read_byte(BMP280_CHIPID_REG);
}

bool bmp280_detect(void)
{
	uint8_t id = bmp280_read_id();
	if(id == BMP280_ID){
		return true;
	}else{
		return false;
	}
}

void bmp280_init(void)
{	
	printf("BMP280 Detecting...\n");
    uint8_t id = bmp280_read_id();
    printf("BMP280 Read ID: %X\n", id);

	uint8_t _lsb, _msb;
	BMP_CONFIG					BMP_CONFIGStructure;
	BMP_OVERSAMPLE_MODE			BMP_OVERSAMPLE_MODEStructure;

    // 温度校准系数读取
	_lsb = bmp280_read_byte(BMP280_DIG_T1_LSB_REG);
	_msb = bmp280_read_byte(BMP280_DIG_T1_MSB_REG);
	bmp280_param.T1 = (((uint16_t)_msb)<<8) + _lsb;		
	_lsb = bmp280_read_byte(BMP280_DIG_T2_LSB_REG);
	_msb = bmp280_read_byte(BMP280_DIG_T2_MSB_REG);
	bmp280_param.T2 = (((uint16_t)_msb)<<8) + _lsb;		
	_lsb = bmp280_read_byte(BMP280_DIG_T3_LSB_REG);
	_msb = bmp280_read_byte(BMP280_DIG_T3_MSB_REG);
	bmp280_param.T3 = (((uint16_t)_msb)<<8) + _lsb;		
	// 压力校准系数读取
	_lsb = bmp280_read_byte(BMP280_DIG_P1_LSB_REG);
	_msb = bmp280_read_byte(BMP280_DIG_P1_MSB_REG);
	bmp280_param.P1 = (((uint16_t)_msb)<<8) + _lsb;		
	_lsb = bmp280_read_byte(BMP280_DIG_P2_LSB_REG);
	_msb = bmp280_read_byte(BMP280_DIG_P2_MSB_REG);
	bmp280_param.P2 = (((uint16_t)_msb)<<8) + _lsb;	
	_lsb = bmp280_read_byte(BMP280_DIG_P3_LSB_REG);
	_msb = bmp280_read_byte(BMP280_DIG_P3_MSB_REG);
	bmp280_param.P3 = (((uint16_t)_msb)<<8) + _lsb;	
	_lsb = bmp280_read_byte(BMP280_DIG_P4_LSB_REG);
	_msb = bmp280_read_byte(BMP280_DIG_P4_MSB_REG);
	bmp280_param.P4 = (((uint16_t)_msb)<<8) + _lsb;	
	_lsb = bmp280_read_byte(BMP280_DIG_P5_LSB_REG);
	_msb = bmp280_read_byte(BMP280_DIG_P5_MSB_REG);
	bmp280_param.P5 = (((uint16_t)_msb)<<8) + _lsb;	
	_lsb = bmp280_read_byte(BMP280_DIG_P6_LSB_REG);
	_msb = bmp280_read_byte(BMP280_DIG_P6_MSB_REG);
	bmp280_param.P6 = (((uint16_t)_msb)<<8) + _lsb;	
	_lsb = bmp280_read_byte(BMP280_DIG_P7_LSB_REG);
	_msb = bmp280_read_byte(BMP280_DIG_P7_MSB_REG);
	bmp280_param.P7 = (((uint16_t)_msb)<<8) + _lsb;	
	_lsb = bmp280_read_byte(BMP280_DIG_P8_LSB_REG);
	_msb = bmp280_read_byte(BMP280_DIG_P8_MSB_REG);
	bmp280_param.P8 = (((uint16_t)_msb)<<8) + _lsb;	
	_lsb = bmp280_read_byte(BMP280_DIG_P9_LSB_REG);
	_msb = bmp280_read_byte(BMP280_DIG_P9_MSB_REG);
	bmp280_param.P9 = (((uint16_t)_msb)<<8) + _lsb;	
    // 软件复位
	bmp280_write_byte(BMP280_RESET_REG,BMP280_RESET_VALUE);	
	//压力过采样设置(SKIP 1-5)
	BMP_OVERSAMPLE_MODEStructure.P_Osample = BMP280_P_MODE_5;
	//温度过采样设置(SKIP 1-5)
	BMP_OVERSAMPLE_MODEStructure.T_Osample = BMP280_T_MODE_5;
	//采样模式设置
	BMP_OVERSAMPLE_MODEStructure.WORKMODE  = BMP280_NORMAL_MODE;
	// 写入配置
	BMP280_Set_TemOversamp(&BMP_OVERSAMPLE_MODEStructure);
	
	//NORMAL_MODE 采样间隔时间设置
	BMP_CONFIGStructure.T_SB = BMP280_T_SB1;
	//IIR滤波因子设置
	BMP_CONFIGStructure.FILTER_COEFFICIENT = BMP280_FILTER_MODE_4;
	//不使用SPI模式
	BMP_CONFIGStructure.SPI_EN = DISABLE;
    // 写入配置
	BMP280_Set_Standby_FILTER(&BMP_CONFIGStructure);
}

// 配置温度压力过采样设置以及测量模式
void BMP280_Set_TemOversamp(BMP_OVERSAMPLE_MODE * Oversample_Mode)
{
	uint8_t Regtmp;
	Regtmp = ((Oversample_Mode->T_Osample)<<5)|
			 ((Oversample_Mode->P_Osample)<<2)|
			 ((Oversample_Mode)->WORKMODE);
	bmp280_write_byte(BMP280_CTRLMEAS_REG,Regtmp);
}

// 设置连续采样间隔以及滤波器系数以及SPI模式配置
void BMP280_Set_Standby_FILTER(BMP_CONFIG * BMP_Config)
{
	uint8_t Regtmp;
	Regtmp = ((BMP_Config->T_SB)<<5)|
			 ((BMP_Config->FILTER_COEFFICIENT)<<2)|
			 ((BMP_Config->SPI_EN));
	bmp280_write_byte(BMP280_CONFIG_REG,Regtmp);
}

// Returns temperature in DegC, resolution is 0.01 DegC. Output value of “5123” equals 51.23 DegC. 
// t_fine carries fine temperature as global value
BMP280_S32_t bmp280_compensate_T_int32(BMP280_S32_t adc_T)
{
	BMP280_S32_t var1, var2, T;
	var1 = ((((adc_T>>3) - ((BMP280_S32_t)dig_T1<<1))) * ((BMP280_S32_t)dig_T2)) >> 11;
	var2 = (((((adc_T>>4) - ((BMP280_S32_t)dig_T1)) * ((adc_T>>4) - ((BMP280_S32_t)dig_T1))) >> 12) * 
	((BMP280_S32_t)dig_T3)) >> 14;
	t_fine = var1 + var2;
	T = (t_fine * 5 + 128) >> 8;
	return T;
}

// Returns pressure in Pa as unsigned 32 bit integer in Q24.8 format (24 integer bits and 8 fractional bits).
// Output value of “24674867” represents 24674867/256 = 96386.2 Pa = 963.862 hPa
BMP280_U32_t bmp280_compensate_P_int64(BMP280_S32_t adc_P)
{
	BMP280_S64_t var1, var2, p;
	var1 = ((BMP280_S64_t)t_fine) - 128000;
	var2 = var1 * var1 * (BMP280_S64_t)dig_P6;
	var2 = var2 + ((var1*(BMP280_S64_t)dig_P5)<<17);
	var2 = var2 + (((BMP280_S64_t)dig_P4)<<35);
	var1 = ((var1 * var1 * (BMP280_S64_t)dig_P3)>>8) + ((var1 * (BMP280_S64_t)dig_P2)<<12);
	var1 = (((((BMP280_S64_t)1)<<47)+var1))*((BMP280_S64_t)dig_P1)>>33;
	if (var1 == 0)
	{
	return 0; // avoid exception caused by division by zero
	}
	p = 1048576-adc_P;
	p = (((p<<31)-var2)*3125)/var1;
	var1 = (((BMP280_S64_t)dig_P9) * (p>>13) * (p>>13)) >> 25;
	var2 = (((BMP280_S64_t)dig_P8) * p) >> 19;
	p = ((p + var1 + var2) >> 8) + (((BMP280_S64_t)dig_P7)<<4);
	return (BMP280_U32_t)p;
}

uint8_t BMP280_GetStatus(uint8_t status_flag)
{
	uint8_t flag;
	flag = bmp280_read_byte(BMP280_STATUS_REG);
	if(flag & status_flag) return 1;
	else return 0;
}

// 实际帕斯卡的256倍
BMP280_U32_t BMP280_Get_Pressure_U32(void)
{
	uint8_t XLsb,_lsb, _msb;
	long signed Bit32;
	BMP280_U32_t pressure;
	XLsb = bmp280_read_byte(BMP280_PRESSURE_XLSB_REG);
	_lsb	 = bmp280_read_byte(BMP280_PRESSURE_LSB_REG);
	_msb	 = bmp280_read_byte(BMP280_PRESSURE_MSB_REG);
	Bit32 = ((long)(_msb << 12))|((long)(_lsb << 4))|(XLsb>>4);	//寄存器的值,组成一个浮点数
	pressure = bmp280_compensate_P_int64(Bit32);  //将传感器值进行补偿
	return pressure;
}

// 实际摄氏度的100倍
BMP280_S32_t BMP280_Get_Temperature_S32(void)
{
	uint8_t XLsb,_lsb, _msb;
	long signed Bit32;
	BMP280_S32_t temperature;
	XLsb = bmp280_read_byte(BMP280_TEMPERATURE_XLSB_REG);
	_lsb	 = bmp280_read_byte(BMP280_TEMPERATURE_LSB_REG);
	_msb	 = bmp280_read_byte(BMP280_TEMPERATURE_MSB_REG);
	Bit32 = ((long)(_msb << 12))|((long)(_lsb << 4))|(XLsb>>4);	//寄存器的值,组成一个浮点数
	temperature = bmp280_compensate_T_int32(Bit32);
	return temperature;
}

// 读取并更新数据
bool bmp280_read(bmp280_data_t *data)
{
	BMP280_U32_t _pressure = BMP280_Get_Pressure_U32();// 256 * Pa
	BMP280_S32_t _temperature = BMP280_Get_Temperature_S32();// 100 * degc
	data->pressure = (float)_pressure/256.0f;
	data->temperature = (float)_temperature/100.0f;
	return true;
}

// 获取状态寄存器数值
uint8_t bmp280_get_status(void)
{
	return bmp280_read_byte(BMP280_STATUS_REG);
}
