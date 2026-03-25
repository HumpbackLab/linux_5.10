/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
 */
#include <linux/regmap.h>

#include "sdhci.h"

/* Host controller CRG */
#define EMMC_CRG_CLK_OFS            0x35c0
#define SDIO0_CRG_CLK_OFS           0x35c0
#define CRG_SRST_REQ                (BIT(16) | BIT(17) | BIT(18))
#define CRG_CLK_EN_MASK             (BIT(0) | BIT(1))
#define CRG_CLK_BIT_OFS             24
#define CRG_CLK_SEL_MASK            (0x7 << CRG_CLK_BIT_OFS)

/* Host dll reset register */
#define EMMC_DLL_RST_OFS            0x35c4
#define SDIO0_DLL_RST_OFS           0x35c4
#define CRG_DLL_SRST_REQ            BIT(1)

/* Host dll phase register */
#define EMMC_DRV_DLL_OFS            0x35c8
#define SDIO0_DRV_DLL_OFS           0x35c8
#define CRG_DRV_PHASE_SHIFT         15
#define CRG_DRV_PHASE_MASK          (0x1F << CRG_DRV_PHASE_SHIFT)

/* Host dll state register */
#define EMMC_DLL_STA_OFS            0x35d8
#define SDIO0_DLL_STA_OFS           0x35d8
#define CRG_P4_DLL_LOCKED           BIT(9)
#define CRG_DS_DLL_READY            BIT(10)
#define CRG_SAM_DLL_READY           BIT(12)

/* Host drv cap config */
#define DRV_STR_SHIFT               4
#define DRV_STR_MASK_GPIO           (0xF << DRV_STR_SHIFT)
#define SR_STR_SHIFT                10
#define SR_STR_MASK_GPIO            (0x1 << SR_STR_SHIFT)
#define NEBULA_VOLT_SW_BVT          1

/* EMMC IO register offset */
#define EMMC_RSTN_GPIO_OFS          0x1C
#define EMMC_CMD_GPIO_OFS           0x30
#define EMMC_D0_GPIO_OFS            0x34
#define EMMC_D1_GPIO_OFS            0x38
#define EMMC_D2_GPIO_OFS            0x3C
#define EMMC_D3_GPIO_OFS            0x40
#define EMMC_D4_GPIO_OFS            0x40
#define EMMC_D5_GPIO_OFS            0x40
#define EMMC_D6_GPIO_OFS            0x40
#define EMMC_D7_GPIO_OFS            0x40
#define EMMC_CLK_GPIO_OFS           0x44
#define EMMC_DQS_GPIO_OFS           0x40
/* SDIO0 IO register offset */
#define SDIO0_CMD_OFS               0x30
#define SDIO0_D0_OFS                0x34
#define SDIO0_D1_OFS                0x38
#define SDIO0_D2_OFS                0x3C
#define SDIO0_D3_OFS                0x40
#define SDIO0_CLK_OFS               0x44
#define SDIO0_DETECT_OFS            0x48
#define SDIO0_PWEN_OFS              0x4C

/* Voltage switch physical address */
#define SDIO0_VOLT_SW_PHY_ADDR      0x1102420c
#define EMMC_VOLT_SW_PHY_ADDR      0x1102420c

#define PWR_CTRL_BY_USER           BIT(0)
#define PWR_EN_FROM_MISC           BIT(4)

#include "sdhci_nebula.h"
#include "platform_priv.h"
#include "platform_timing.h"

static const nebula_crg_mask g_crg_mask = NEBULA_CRG_MASK_DESC;

/* EMMC fixed timing parameter */
static nebula_timing g_timing_gpio_emmc[] = {
	[MMC_TIMING_LEGACY] = {
		.data_valid = true,
		.timing[IO_TYPE_CLK] = fixed_gpio_drv(TM_LVL_2, SR_LVL_0),
		.timing[IO_TYPE_CMD] = fixed_gpio_drv(TM_LVL_2, SR_LVL_0),
		.timing[IO_TYPE_RST] = fixed_gpio_drv(TM_LVL_3, SR_LVL_0),
		.timing[IO_TYPE_DATA] = fixed_gpio_drv(TM_LVL_2, SR_LVL_0),
		fixed_drv_samp_phase(PHASE_LVL_16, PHASE_LVL_0),
	},
	[MMC_TIMING_MMC_HS] = {
		.data_valid = true,
		.timing[IO_TYPE_CLK] = fixed_gpio_drv(TM_LVL_2, SR_LVL_0),
		.timing[IO_TYPE_CMD] = fixed_gpio_drv(TM_LVL_3, SR_LVL_0),
		.timing[IO_TYPE_RST] = fixed_gpio_drv(TM_LVL_3, SR_LVL_0),
		.timing[IO_TYPE_DATA] = fixed_gpio_drv(TM_LVL_3, SR_LVL_0),
		fixed_drv_samp_phase(PHASE_LVL_16, PHASE_LVL_0),
	},
	[MMC_TIMING_MMC_HS200] = {
		.data_valid = true,
		.timing[IO_TYPE_CLK] = fixed_gpio_drv(TM_LVL_3, SR_LVL_0),
		.timing[IO_TYPE_CMD] = fixed_gpio_drv(TM_LVL_3, SR_LVL_0),
		.timing[IO_TYPE_RST] = fixed_gpio_drv(TM_LVL_3, SR_LVL_0),
		.timing[IO_TYPE_DATA] = fixed_gpio_drv(TM_LVL_3, SR_LVL_0),
		fixed_drv_phase_only(PHASE_LVL_18),
	},
};

/* EMMC info struct */
static const nebula_info g_gpio_emmc_info = \
	nebula_emmc_info_desc(g_timing_gpio_emmc);

/* SDIO0 fixed timing parameter */
static nebula_timing g_timing_gpio_sdio0[] = {
	[MMC_TIMING_LEGACY] = {
		.data_valid = true,
		.timing[IO_TYPE_CLK] = fixed_gpio_drv(TM_LVL_1, SR_LVL_0),
		.timing[IO_TYPE_CMD] = fixed_gpio_drv(TM_LVL_0, SR_LVL_0),
		.timing[IO_TYPE_DATA] = fixed_gpio_drv(TM_LVL_0, SR_LVL_0),
		fixed_drv_samp_phase(PHASE_LVL_20, PHASE_LVL_0),
	},
	[MMC_TIMING_SD_HS] = {
		.data_valid = true,
		.timing[IO_TYPE_CLK] = fixed_gpio_drv(TM_LVL_5, SR_LVL_0),
		.timing[IO_TYPE_CMD] = fixed_gpio_drv(TM_LVL_2, SR_LVL_0),
		.timing[IO_TYPE_DATA] = fixed_gpio_drv(TM_LVL_2, SR_LVL_0),
		fixed_drv_samp_phase(PHASE_LVL_22, PHASE_LVL_0),
	},
	[MMC_TIMING_UHS_SDR12] = {
		.data_valid = true,
		.timing[IO_TYPE_CLK] = fixed_gpio_drv(TM_LVL_7, SR_LVL_0),
		.timing[IO_TYPE_CMD] = fixed_gpio_drv(TM_LVL_6, SR_LVL_0),
		.timing[IO_TYPE_DATA] = fixed_gpio_drv(TM_LVL_6, SR_LVL_0),
		fixed_drv_samp_phase(PHASE_LVL_16, PHASE_LVL_0),
	},
	[MMC_TIMING_UHS_SDR25] = {
		.data_valid = true,
		.timing[IO_TYPE_CLK] = fixed_gpio_drv(TM_LVL_7, SR_LVL_0),
		.timing[IO_TYPE_CMD] = fixed_gpio_drv(TM_LVL_6, SR_LVL_0),
		.timing[IO_TYPE_DATA] = fixed_gpio_drv(TM_LVL_6, SR_LVL_0),
		fixed_drv_samp_phase(PHASE_LVL_16, PHASE_LVL_0),
	},
	[MMC_TIMING_UHS_SDR50] = {
		.data_valid = true,
		.timing[IO_TYPE_CLK] = fixed_gpio_drv(TM_LVL_6, SR_LVL_0),
		.timing[IO_TYPE_CMD] = fixed_gpio_drv(TM_LVL_6, SR_LVL_0),
		.timing[IO_TYPE_DATA] = fixed_gpio_drv(TM_LVL_6, SR_LVL_0),
		fixed_drv_phase_only(PHASE_LVL_20),
	},
	[MMC_TIMING_UHS_SDR104] = {
		.data_valid = true,
		.timing[IO_TYPE_CLK] = fixed_gpio_drv(TM_LVL_6, SR_LVL_0),
		.timing[IO_TYPE_CMD] = fixed_gpio_drv(TM_LVL_6, SR_LVL_0),
		.timing[IO_TYPE_DATA] = fixed_gpio_drv(TM_LVL_6, SR_LVL_0),
		fixed_drv_phase_only(PHASE_LVL_20),
	},
};

/* SDIO0 info struct */
static const nebula_info g_gpio_sdio0_info = \
	nebula_sdio0_info_desc(g_timing_gpio_sdio0);

int plat_host_pre_init(struct platform_device *pdev, struct sdhci_host *host)
{
	struct sdhci_nebula *nebula = nebula_priv(host);

	nebula->mask = &g_crg_mask;
	if (nebula->devid == MMC_DEV_TYPE_MMC_0) {
		nebula->info = &g_gpio_emmc_info;
	} else if (nebula->devid == MMC_DEV_TYPE_SDIO_0) {
		nebula->info = &g_gpio_sdio0_info;
		nebula->priv_cap |= NEBULA_CAP_VOLT_SW;
	} else {
		pr_err("error: invalid device\n");
		return -EINVAL;
	}

	return ERET_SUCCESS;
}

void plat_extra_init(struct sdhci_host *host)
{
	struct sdhci_nebula *nebula = nebula_priv(host);

	if (nebula->devid == MMC_DEV_TYPE_MMC_0) {
		plat_set_emmc_type(host);
	}
}

static int priv_plat_set_io_power_switch_misc(struct sdhci_host *host)
{
	u32 val = 0;
	void __iomem *viraddr;
	struct sdhci_nebula *nebula = nebula_priv(host);

	viraddr = ioremap(nebula->info->volt_sw_phy_addr, sizeof(u32));
	if (viraddr == NULL) {
		pr_err("%s: volt switch ioremap error.\n", mmc_hostname(host->mmc));
		return -ENOMEM;
	}

	val = readl(viraddr);
	val |= PWR_CTRL_BY_USER;
	val |= PWR_EN_FROM_MISC;
	writel(val, viraddr);

	iounmap(viraddr);

	return ERET_SUCCESS;
}

static void priv_plat_mux_init(struct sdhci_host *host)
{
	u32 i;
	u32 bus_width = 1;
	struct sdhci_nebula *nebula = nebula_priv(host);
	const nebula_info *info = nebula->info;

	if (host->mmc->caps & MMC_CAP_8_BIT_DATA) {
		bus_width = (1 << MMC_BUS_WIDTH_8);
	} else if (host->mmc->caps & MMC_CAP_4_BIT_DATA) {
		bus_width = (1 << MMC_BUS_WIDTH_4);
	}

	if (nebula->devid == MMC_DEV_TYPE_MMC_0) {
		regmap_write(nebula->iocfg_regmap, info->io_offset[IO_TYPE_CLK], 0x1251); /* 0x1251: pinmux value */

		regmap_write(nebula->iocfg_regmap, info->io_offset[IO_TYPE_CMD], 0x1131); /* 0x1131: pinmux value */

		for (i = IO_TYPE_D0; i < (IO_TYPE_D0 + bus_width); i++)
			regmap_write(nebula->iocfg_regmap, info->io_offset[i], 0x1131); /* 0x1131: pinmux value */

		regmap_write(nebula->iocfg_regmap, info->io_offset[IO_TYPE_RST], 0x1135); /* 0x1135: pinmux value */
	} else if (nebula->devid == MMC_DEV_TYPE_SDIO_0) {
		regmap_write(nebula->iocfg_regmap, info->io_offset[IO_TYPE_DET], 0x1131); /* 0x1131: pinmux value */
		regmap_write(nebula->iocfg_regmap, info->io_offset[IO_TYPE_PWE], 0x1131); /* 0x1131: pinmux value */

		regmap_write(nebula->iocfg_regmap, info->io_offset[IO_TYPE_CLK], 0x1251); /* 0x1251: pinmux value */
		regmap_write(nebula->iocfg_regmap, info->io_offset[IO_TYPE_CMD], 0x1131); /* 0x1131: pinmux value */

		for (i = IO_TYPE_D0; i < (IO_TYPE_D0 + bus_width); i++)
			regmap_write(nebula->iocfg_regmap, info->io_offset[i], 0x1131); /* 0x1131: pinmux value */
	}
}

static int priv_plat_voltage_switch(struct sdhci_host *host, struct mmc_ios *ios)
{
	u32 val;
	void __iomem *viraddr;
	struct sdhci_nebula *nebula = nebula_priv(host);

	if (ios == NULL || nebula->info->volt_sw_phy_addr == 0) {
		pr_err("%s: ios or volt_sw_phy_addr is invalid.\n",
			mmc_hostname(host->mmc));
		return -EINVAL;
	}

	viraddr = ioremap(nebula->info->volt_sw_phy_addr, sizeof(u32));
	if (viraddr == NULL) {
		pr_err("%s: volt switch ioremap error.\n", mmc_hostname(host->mmc));
		return -ENOMEM;
	}

	val = readl(viraddr);

	if (ios->signal_voltage == MMC_SIGNAL_VOLTAGE_180) {
		val |= PWRSW_SEL_1V8;
		writel(val, viraddr);

		usleep_range(5500, 6500); /* Sleep between 5500 and 6500us */

		val |= IO_MODE_SEL_1V8;
		writel(val, viraddr);
	} else if (ios->signal_voltage == MMC_SIGNAL_VOLTAGE_330) {
		val &= ~IO_MODE_SEL_1V8;
		writel(val, viraddr);

		usleep_range(1000, 2000); /* Sleep between 1000 and 2000us */

		val &= ~PWRSW_SEL_1V8;
		writel(val, viraddr);

		usleep_range(4000, 5000); /* Sleep between 4000 and 5000us */
	}

	iounmap(viraddr);

	return ERET_SUCCESS;
}

static void priv_plat_voltage_init(struct sdhci_host *host)
{
	struct sdhci_nebula *nebula = nebula_priv(host);
	struct mmc_ios *ios = &host->mmc->ios;

	/* when priv_quirk not set fix 3.3V or fix 1.8V, default value is 3.3V */
	ios->signal_voltage = MMC_SIGNAL_VOLTAGE_330;

	if (nebula->priv_quirk & NEBULA_QUIRK_FIX_SIGNAL_VOLTAGE_330)
		ios->signal_voltage = MMC_SIGNAL_VOLTAGE_330;
	else if (nebula->priv_quirk & NEBULA_QUIRK_FIX_SIGNAL_VOLTAGE_180)
		ios->signal_voltage = MMC_SIGNAL_VOLTAGE_180;

	priv_plat_voltage_switch(host, ios);
}

int plat_voltage_switch(struct sdhci_host *host, struct mmc_ios *ios)
{
	struct sdhci_nebula *nebula = nebula_priv(host);

	if ((nebula->priv_quirk & NEBULA_QUIRK_FIX_SIGNAL_VOLTAGE_330) ||
	    (nebula->priv_quirk & NEBULA_QUIRK_FIX_SIGNAL_VOLTAGE_180))
		return ERET_SUCCESS;

	return priv_plat_voltage_switch(host, ios);
}

void plat_caps_quirks_init(struct sdhci_host *host)
{
	struct sdhci_nebula *nebula = nebula_priv(host);

	plat_comm_caps_quirks_init(host);

	plat_set_mmc_bus_width(host);

	priv_plat_set_io_power_switch_misc(host);
	priv_plat_voltage_init(host);

	priv_plat_mux_init(host);

	if ((host->mmc->caps2 & MMC_CAP2_NO_SDIO) == 0)
		nebula->priv_cap |= NEBULA_CAP_PM_RUNTIME;
}

