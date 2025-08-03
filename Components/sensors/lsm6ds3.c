#include "lsm6ds3.h"
#include "lsm6ds3_reg.h"

#define DEG2RAD 0.01745329251994f
#define GRAVITY_MS2 9.80665f

int16_t acc_raw[3];     // ACC原始数据
int16_t gyro_raw[3];    // GYRO原始数据
int16_t temp_raw;       // Temperature原始数据
uint32_t timestamp_raw; // TimeStamp原始数据
stmdev_ctx_t dev_ctx;   // 设备控制句柄

//底层接口函数实现
static int32_t platform_write(void *handle, uint8_t reg, uint8_t *bufp, uint16_t len)
{
    HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_RESET);
    HAL_SPI_Transmit(handle, &reg, 1, HAL_MAX_DELAY);
    HAL_SPI_Transmit(handle, bufp, len, HAL_MAX_DELAY);
    HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_SET);
    return 0;
}

static int32_t platform_read(void *handle, uint8_t reg, uint8_t *bufp, uint16_t len)
{
    reg |= 0x80;
    HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_RESET);
    HAL_SPI_Transmit(handle, &reg, 1, HAL_MAX_DELAY);
    HAL_SPI_Receive(handle, bufp, len, HAL_MAX_DELAY);
    HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_SET);
    return 0;
}

bool lsm6ds3_init(void)
{
	uint8_t id = 0;
	uint8_t rst = 0;
	// 读写函数指针初始化
	dev_ctx.write_reg 	= platform_write;
	dev_ctx.read_reg 	= platform_read;
	lsm6ds3_device_id_get(&dev_ctx, &id);
	if(id != LSM6DS3_ID){
		printf("LSM6DS3 Detected Failed\n");
		return false;
	}
	printf("LSM6DS3 Detected\n");
	printf("LSM6DS3 Reset\r\n");
	lsm6ds3_reset_set(&dev_ctx, PROPERTY_ENABLE);
	// do {
	//     lsm6ds3_reset_get(&dev_ctx, &rst);
	// } while (rst);
	usleep(100 * 1000);//wait 100ms

	// Enable Block Data Update
	lsm6ds3_block_data_update_set(&dev_ctx, PROPERTY_ENABLE);
	lsm6ds3_xl_full_scale_set(&dev_ctx, LSM6DS3_16g);
	lsm6ds3_gy_full_scale_set(&dev_ctx, LSM6DS3_2000dps);
	lsm6ds3_xl_data_rate_set(&dev_ctx, LSM6DS3_XL_ODR_1k66Hz);
	lsm6ds3_gy_data_rate_set(&dev_ctx, LSM6DS3_GY_ODR_1k66Hz);
	printf("LSM6DS3 Init Done\n");
	return true;
}

// accxyz: g
bool lsm6ds3_read_acc_g(float *accx, float *accy, float *accz)
{
	int16_t acc_raw[3];
	float acc_g[3];
	memset(acc_raw, 0x00, 3 * sizeof(int16_t));
	lsm6ds3_acceleration_raw_get(&dev_ctx, acc_raw);
	acc_g[0] = lsm6ds3_from_fs16g_to_mg(acc_raw[0]) / 1000.0f;
	acc_g[1] = lsm6ds3_from_fs16g_to_mg(acc_raw[1]) / 1000.0f;
	acc_g[2] = lsm6ds3_from_fs16g_to_mg(acc_raw[2]) / 1000.0f;
	return true;
}

// gyroxyz: dps
bool lsm6ds3_read_gyro_dps(float *gyrox, float *gyroy, float *gyroz)
{
	int16_t gyro_raw[3];
	float gyro_dps[3];
	memset(gyro_raw, 0x00, 3 * sizeof(int16_t));
	lsm6ds3_angular_rate_raw_get(&dev_ctx, gyro_raw);
	gyro_dps[0] = lsm6ds3_from_fs2000dps_to_mdps(gyro_raw[0]) / 1000.0f;
	gyro_dps[1] = lsm6ds3_from_fs2000dps_to_mdps(gyro_raw[1]) / 1000.0f;
	gyro_dps[2] = lsm6ds3_from_fs2000dps_to_mdps(gyro_raw[2]) / 1000.0f;
	return true;
}

// temperature: deg Celsius
bool lsm6ds3_read_temp_degC(float *temperature)
{
	int16_t temp_raw;
	memset(&temp_raw, 0x00, sizeof(int16_t));
	lsm6ds3_temperature_raw_get(&dev_ctx, &temp_raw);
	*temperature = lsm6ds3_from_lsb_to_celsius(temp_raw);
	return true;
}

bool lsm6ds3_read(lsm6ds3_data_t *data)
{
	int16_t acc_raw[3];
	memset(acc_raw, 0x00, 3 * sizeof(int16_t));
	int16_t gyro_raw[3];
	memset(gyro_raw, 0x00, 3 * sizeof(int16_t));
	int16_t temp_raw;
	memset(&temp_raw, 0x00, sizeof(int16_t));

	lsm6ds3_acceleration_raw_get(&dev_ctx, acc_raw);//6
	lsm6ds3_angular_rate_raw_get(&dev_ctx, gyro_raw);//6
	lsm6ds3_temperature_raw_get(&dev_ctx, &temp_raw);//2
	data->acc_g[0] = lsm6ds3_from_fs16g_to_mg(acc_raw[0]) / 1000.0f;
	data->acc_g[1] = lsm6ds3_from_fs16g_to_mg(acc_raw[1]) / 1000.0f;
	data->acc_g[2] = lsm6ds3_from_fs16g_to_mg(acc_raw[2]) / 1000.0f;
	data->acc_ms2[0] = data->acc_g[0] * GRAVITY_MS2;
	data->acc_ms2[1] = data->acc_g[1] * GRAVITY_MS2;
	data->acc_ms2[2] = data->acc_g[2] * GRAVITY_MS2;
	
	data->gyro_dps[0] = lsm6ds3_from_fs2000dps_to_mdps(gyro_raw[0]) / 1000.0f;
	data->gyro_dps[1] = lsm6ds3_from_fs2000dps_to_mdps(gyro_raw[1]) / 1000.0f;
	data->gyro_dps[2] = lsm6ds3_from_fs2000dps_to_mdps(gyro_raw[2]) / 1000.0f;
	data->gyro_radps[0] = DEG2RAD * data->gyro_dps[0];
	data->gyro_radps[1] = DEG2RAD * data->gyro_dps[1];
	data->gyro_radps[2] = DEG2RAD * data->gyro_dps[2];
	data->temperature_degC = lsm6ds3_from_lsb_to_celsius(temp_raw);
	return true;
}

// 对加速度计施加校准数据 返回值为校准之后的模值(g)
float lsm6ds3_apply_calib_data(lsm6ds3_data_t *data, lsm6ds3_calib_data_t *calib_data)
{
    float gx_corr = (data->acc_g[0] - calib_data->x_bias) / calib_data->x_scale;
    float gy_corr = (data->acc_g[1] - calib_data->y_bias) / calib_data->y_scale;
    float gz_corr = (data->acc_g[2] - calib_data->z_bias) / calib_data->z_scale;
    float norm_corr = calib_data->average_scale * sqrt(gx_corr*gx_corr + gy_corr*gy_corr + gz_corr*gz_corr);

    data->acc_g[0] = gx_corr * calib_data->average_scale;
    data->acc_g[1] = gy_corr * calib_data->average_scale;
    data->acc_g[2] = gz_corr * calib_data->average_scale;
	// 更新其他相关数据
	data->acc_ms2[0] = data->acc_g[0] * GRAVITY_MS2;
	data->acc_ms2[1] = data->acc_g[1] * GRAVITY_MS2;
	data->acc_ms2[2] = data->acc_g[2] * GRAVITY_MS2;
    return norm_corr;
}
