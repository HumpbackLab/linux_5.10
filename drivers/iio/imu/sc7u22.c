// SPDX-License-Identifier: GPL-2.0-only
/* SC7U22 register operations based on ncerzzk's rk3506 IIO driver. */
#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <asm/unaligned.h>

#include "tidesense_imu.h"

#define SC_WHO_AM_I       0x01
#define SC_COM_CONF       0x04
#define SC_INT1_SEL1      0x05
#define SC_INT1_SEL2      0x06
#define SC_STATUS         0x0b
#define SC_ACC_XH         0x0c
#define SC_FIFO_CFG0      0x1c
#define SC_FIFO_CFG1      0x1d
#define SC_ACC_CONF       0x40
#define SC_ACC_RANGE      0x41
#define SC_GYR_CONF       0x42
#define SC_GYR_RANGE      0x43
#define SC_RESET          0x4a
#define SC_PWR_CTRL       0x7d
#define SC_SEG_SEL        0x7f
#define SC_ID             0x6a
#define SC_BDU            BIT(6)
#define SC_AUTOINC        BIT(4)
#define SC_COM_DEFAULT    (SC_BDU | SC_AUTOINC) /* push-pull, active high */
#define SC_INT_GYR        BIT(2)
#define SC_READY          (BIT(0) | BIT(1))
#define SC_CONF_ERROR     (BIT(4) | BIT(5))
#define SC_PERFORMANCE    BIT(7)
#define SC_BWP_NORMAL     (2 << 4)
#define SC_ODR_200        9
#define SC_ODR_400        10
#define SC_16G            3
#define SC_2000DPS        0
#define SC_POWER_AGT      (BIT(1) | BIT(2) | BIT(3))

static void sc_stop(struct tide_imu *st)
{
	tide_imu_write(st, SC_INT1_SEL1, 0);
	tide_imu_write(st, SC_INT1_SEL2, 0);
	tide_imu_write(st, SC_PWR_CTRL, 0);
}

static int sc_start(struct tide_imu *st, unsigned int rate)
{
	/* Normal bandwidth minimizes averaging at 200 Hz; the main data path
	 * has no unfiltered mode. ACC averages 2 and GYR averages 4 samples.
	 */
	u8 conf = SC_PERFORMANCE | SC_BWP_NORMAL |
		(rate == 400 ? SC_ODR_400 : SC_ODR_200);
	const struct { u8 reg, value; } config[] = {
		{ SC_SEG_SEL, 0 }, { SC_COM_CONF, SC_COM_DEFAULT },
		{ SC_INT1_SEL1, 0 }, { SC_INT1_SEL2, 0 }, { SC_PWR_CTRL, 0 },
		{ SC_ACC_RANGE, SC_16G }, { SC_GYR_RANGE, SC_2000DPS },
		{ SC_ACC_CONF, conf }, { SC_GYR_CONF, conf },
		{ SC_FIFO_CFG0, 0 }, { SC_FIFO_CFG1, 0 },
		{ SC_PWR_CTRL, SC_POWER_AGT },
	};
	u8 raw[12], status;
	unsigned int i;
	int ret;

	for (i = 0; i < ARRAY_SIZE(config); ++i) {
		ret = tide_imu_write_checked(st, config[i].reg, config[i].value);
		if (ret)
			return ret;
	}
	msleep(60);
	ret = tide_imu_read(st, SC_STATUS, &status, 1);
	if (ret || (status & SC_CONF_ERROR))
		return ret ?: -EIO;
	/* Clear held startup data before routing the next gyro DRDY to INT1. */
	return tide_imu_read(st, SC_ACC_XH, raw, sizeof(raw));
}

static int sc_init(struct tide_imu *st)
{
	int ret;

	ret = tide_imu_write(st, SC_SEG_SEL, 0);
	if (ret)
		return ret;
	ret = tide_imu_verify(st, SC_WHO_AM_I, SC_ID);
	if (ret)
		return ret;
	ret = tide_imu_write(st, SC_COM_CONF, SC_COM_DEFAULT);
	if (ret)
		return ret;
	ret = tide_imu_write(st, SC_RESET, 0xa5);
	if (ret)
		return ret;
	ret = tide_imu_write(st, SC_RESET, 0xa5);
	if (ret)
		return ret;
	msleep(200);
	sc_stop(st);
	return 0;
}

static int sc_read_axes(struct tide_imu *st, __le16 axes[6])
{
	u8 raw[1 + 6 * sizeof(__le16)];
	int i, ret;

	ret = tide_imu_read(st, SC_STATUS, raw, sizeof(raw));
	if (ret)
		return ret;
	if ((raw[0] & SC_READY) != SC_READY || (raw[0] & SC_CONF_ERROR))
		return 0;

	for (i = 0; i < 6; ++i)
		axes[i] = cpu_to_le16(get_unaligned_be16(raw + 1 + i * 2));
	return 1;
}

const struct tide_imu_chip tide_imu_sc7u22 = {
	.name = "sc7u22",
	.whoami_reg = SC_WHO_AM_I,
	.whoami_value = SC_ID,
	.spi_preamble = true,
	.drdy_reg = SC_INT1_SEL1,
	.drdy_value = SC_INT_GYR,
	.default_rate = 200,
	.alternate_rate = 400,
	.accel_scale = 4788403,
	.gyro_scale = 1065264,
	.init = sc_init,
	.start = sc_start,
	.stop = sc_stop,
	.read_axes = sc_read_axes,
};
