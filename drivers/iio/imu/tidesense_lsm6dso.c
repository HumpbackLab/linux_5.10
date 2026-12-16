// SPDX-License-Identifier: GPL-2.0-only
/* LSM6DSO register setup follows the TideSense Nano st_lsm6dsx driver. */
#include <linux/delay.h>
#include <linux/iio/iio.h>
#include <linux/string.h>

#include "tidesense_imu.h"

#define LSM6DSO_WHO_AM_I     0x0f
#define LSM6DSO_ID           0x6c
#define LSM6DSO_INT1_CTRL    0x0d
#define LSM6DSO_CTRL1_XL     0x10
#define LSM6DSO_CTRL2_G      0x11
#define LSM6DSO_CTRL3_C      0x12
#define LSM6DSO_STATUS       0x1e
#define LSM6DSO_OUTX_L_G     0x22
#define LSM6DSO_OUTX_L_XL    0x28
#define LSM6DSO_COUNTER_BDR1 0x0b
#define LSM6DSO_DRDY_PULSED  BIT(7)
#define LSM6DSO_INT1_DRDY_G  BIT(1)
#define LSM6DSO_BDU          BIT(6)
#define LSM6DSO_IF_INC       BIT(2)
#define LSM6DSO_SW_RESET     BIT(0)
#define LSM6DSO_ODR_208      (5 << 4)
#define LSM6DSO_FS_XL_16G    BIT(2)
#define LSM6DSO_FS_G_2000DPS (BIT(3) | BIT(2))
#define LSM6DSO_RATE_HZ      208
#define LSM6DSO_ACCEL_SCALE  IIO_G_TO_M_S_2(488000)
#define LSM6DSO_GYRO_SCALE   IIO_DEGREE_TO_RAD(70000000)
#define LSM6DSO_READY        (BIT(0) | BIT(1))
#define LSM6DSO_VECTOR_BYTES (3 * sizeof(__le16))
#define LSM6DSO_AXES_BYTES   (2 * LSM6DSO_VECTOR_BYTES)
#define LSM6DSO_SCAN_BYTES   (LSM6DSO_OUTX_L_G - LSM6DSO_STATUS + LSM6DSO_AXES_BYTES)

static int lsm6dso_init(struct tide_imu *st)
{
	int ret;

	ret = tide_imu_write(st, LSM6DSO_CTRL3_C, LSM6DSO_SW_RESET);
	if (ret)
		return ret;
	msleep(50);
	ret = tide_imu_write(st, LSM6DSO_CTRL3_C, LSM6DSO_BDU | LSM6DSO_IF_INC);
	if (ret)
		return ret;
	/* Use the same pulsed, active-high INT1 as the CV610 implementation. */
	return tide_imu_write(st, LSM6DSO_COUNTER_BDR1, LSM6DSO_DRDY_PULSED);
}

static int lsm6dso_start(struct tide_imu *st, unsigned int rate)
{
	const u8 accel = LSM6DSO_ODR_208 | LSM6DSO_FS_XL_16G;
	const u8 gyro = LSM6DSO_ODR_208 | LSM6DSO_FS_G_2000DPS;
	u8 axes[LSM6DSO_AXES_BYTES];
	int ret;

	ret = tide_imu_write_checked(st, LSM6DSO_CTRL1_XL, accel);
	if (ret)
		return ret;
	ret = tide_imu_write_checked(st, LSM6DSO_CTRL2_G, gyro);
	if (ret)
		return ret;
	msleep(60);
	/* Clear held data before enabling the gyro data-ready route. */
	return tide_imu_read(st, LSM6DSO_OUTX_L_G, axes, sizeof(axes));
}

static void lsm6dso_stop(struct tide_imu *st)
{
	tide_imu_write(st, LSM6DSO_INT1_CTRL, 0);
	tide_imu_write(st, LSM6DSO_CTRL1_XL, 0);
	tide_imu_write(st, LSM6DSO_CTRL2_G, 0);
}

static int lsm6dso_read_axes(struct tide_imu *st, __le16 axes[6])
{
	u8 raw[LSM6DSO_SCAN_BYTES];
	int ret;

	ret = tide_imu_read(st, LSM6DSO_STATUS, raw, sizeof(raw));
	if (ret)
		return ret;
	if ((raw[0] & LSM6DSO_READY) != LSM6DSO_READY)
		return 0;

	/* ST puts the little-endian gyro vector first in the register map. */
	memcpy(axes, raw + LSM6DSO_OUTX_L_XL - LSM6DSO_STATUS, LSM6DSO_VECTOR_BYTES);
	memcpy(axes + 3, raw + LSM6DSO_OUTX_L_G - LSM6DSO_STATUS, LSM6DSO_VECTOR_BYTES);
	return 1;
}

const struct tide_imu_chip tide_imu_lsm6dso = {
	.name = "lsm6dso",
	.whoami_reg = LSM6DSO_WHO_AM_I,
	.whoami_value = LSM6DSO_ID,
	.drdy_reg = LSM6DSO_INT1_CTRL,
	.drdy_value = LSM6DSO_INT1_DRDY_G,
	.default_rate = LSM6DSO_RATE_HZ,
	.accel_scale = LSM6DSO_ACCEL_SCALE,
	.gyro_scale = LSM6DSO_GYRO_SCALE,
	.init = lsm6dso_init,
	.start = lsm6dso_start,
	.stop = lsm6dso_stop,
	.read_axes = lsm6dso_read_axes,
};
