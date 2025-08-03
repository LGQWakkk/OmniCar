#pragma once

#include "system.h"
#include "spi.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct{
	float acc_g[3];
	float acc_ms2[3];
	float gyro_dps[3];
	float gyro_radps[3];
	float temperature_degC;
}lsm6ds3_data_t;

typedef struct{
    float x_scale;
    float y_scale;
    float z_scale;
    float x_bias;
    float y_bias;
    float z_bias;
    float average_scale; // 平均比例 用于恢复实际g值
}lsm6ds3_calib_data_t;

static int32_t platform_write(void *handle, uint8_t reg, uint8_t *data, uint16_t len);
static int32_t platform_read(void *handle, uint8_t reg, uint8_t *data, uint16_t len);
bool lsm6ds3_init(void);

#define LSM6DS3_ID 0x69
bool lsm6ds3_read_acc_g(float *accx, float *accy, float *accz);
bool lsm6ds3_read_gyro_dps(float *gyrox, float *gyroy, float *gyroz);
bool lsm6ds3_read_temp_degC(float *temperature);
bool lsm6ds3_read(lsm6ds3_data_t *data);
float lsm6ds3_apply_calib_data(lsm6ds3_data_t *data, lsm6ds3_calib_data_t *calib_data);
