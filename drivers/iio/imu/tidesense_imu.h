/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _TIDESENSE_IMU_H
#define _TIDESENSE_IMU_H

#include <linux/types.h>

struct tide_imu;

struct tide_imu_chip {
	const char *name;
	u8 whoami_reg;
	u8 whoami_value;
	bool spi_preamble;
	u8 drdy_reg;
	u8 drdy_value;
	unsigned int default_rate;
	unsigned int alternate_rate;
	int accel_scale;
	int gyro_scale;
	int (*init)(struct tide_imu *st);
	int (*start)(struct tide_imu *st, unsigned int rate);
	void (*stop)(struct tide_imu *st);
	/* Accel XYZ then gyro XYZ. Return 1 when ready, 0 when idle or -errno. */
	int (*read_axes)(struct tide_imu *st, __le16 axes[6]);
};

extern const struct tide_imu_chip tide_imu_sc7u22;
extern const struct tide_imu_chip tide_imu_lsm6dso;

int tide_imu_read(struct tide_imu *st, u8 reg, void *buf, unsigned int len);
int tide_imu_write(struct tide_imu *st, u8 reg, u8 value);
int tide_imu_verify(struct tide_imu *st, u8 reg, u8 value);
int tide_imu_write_checked(struct tide_imu *st, u8 reg, u8 value);

#endif /* _TIDESENSE_IMU_H */
