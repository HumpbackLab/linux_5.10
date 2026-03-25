/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2023. All rights reserved.
 */

#include "asm/delay.h"
#include "linux/compiler.h"
#include "linux/dev_printk.h"
#include "linux/device.h"
#include "linux/firmware.h"
#include "linux/printk.h"
#include <linux/securec.h>
#include "linux/err.h"
#include <linux/io.h>
#include <linux/clk.h>
#include <linux/reset.h>
#include <linux/delay.h>
#include <linux/of_platform.h>
#include <linux/phy/phy.h>
#include <linux/platform_device.h>

enum h10cc_reg_base {
	AHB_MISC,
	CRG,
	UPS_PHY,
	SYS_CTRL_REG,
	USB3_CTRL_PCS,
	REG_BASE_NUM
};

#define MAX_REG_NAME_LEN 100
#define REG_BIT_LEN 32

static char h10cc_reg_names[][MAX_REG_NAME_LEN] = {
	"ahb_misc", "crg", "ups_phy", "sys_ctrl_reg", "usb3_ctrl_pcs"
};

static char usb_fw_name[] = "firmware_usb.bin";

static char pcie_fw_name[] = "firmware_pcie.bin";

static char usb_adapt_fw_name[] = "firmware_usb_adapt.bin";


enum h10cc_phy_mode {
	PCIE_X2 = 0,
	PCIE_X1,
	USB_PORT1,
	INVALID_PHY_MODE,
};

enum phy_type {
	X1PHY,
	X2PHY,
};

#define LANES_STR_LEN 20

struct h10cc_phy_pri {
	enum phy_type type;
	const struct phy_ops *ops;
};

struct h10cc_phy {
	void __iomem *reg_base[REG_BASE_NUM];

	struct platform_device *pdev;

	enum h10cc_phy_mode phy_mode;

	const struct firmware *fw;

	const struct firmware *usb_adapt_fw;

	const struct h10cc_phy_pri *pri;
};

static u32 h10cc_getbits(enum h10cc_reg_base base, unsigned long offset,
				u8 start_bit, u8 end_bit,
				struct h10cc_phy *h10cc)
{
	volatile void __iomem *addr = h10cc->reg_base[base] + offset;

	u32 value = readl(addr);
	u32 mask = ((1 << (end_bit - start_bit + 1)) - 1) << start_bit;
	return (value & mask) >> start_bit;
}

static void h10cc_setbits(enum h10cc_reg_base base, unsigned long offset,
				 u8 start_bit, u8 end_bit, u32 val,
				 struct h10cc_phy *h10cc)
{
	volatile void __iomem *addr = h10cc->reg_base[base] + offset;
	u8 bits = end_bit - start_bit + 1;

	dev_dbg(&h10cc->pdev->dev, "regbase: %lx, off: %lx, start_bit: %d, end_bit: %d, val: %x\n", \
		(unsigned long)h10cc->reg_base[base], offset, start_bit, end_bit, val);
	if (likely(bits != REG_BIT_LEN)) {
		writel((readl(addr) & (~(((1 << bits) - 1) << start_bit))) |
			       ((val & ((1 << bits) - 1)) << start_bit),
		       addr);
	} else {
		writel(val, addr);
	}
}

enum action_type { SEQUENCE_END, FUNCTION, SET_REG };

typedef int (*action)(struct h10cc_phy *);

struct phy_configure_sequence {
	enum action_type type;
	union {
		action action;
		struct {
			enum h10cc_reg_base base;
			unsigned long offset;
			u8 start_bit;
			u8 end_bit;
			u32 val;
		} set_reg;
	};
};

static int wait_1000ns(struct h10cc_phy __always_unused *h10cc)
{
	udelay(1);
	return 0;
}

static int wait_2000ns(struct h10cc_phy __always_unused *h10cc)
{
	udelay(2);
	return 0;
}

#define FW_SZ (SZ_1K * 24)
#define SRAM_OFFSET 0x6000
#define FW_OFFSET 0x8000

static int clear_sram(struct h10cc_phy *h10cc)
{
	int ret;
	ret = memset_s(h10cc->reg_base[UPS_PHY] + SRAM_OFFSET, FW_SZ, 0, FW_SZ);
	if (unlikely(ret != EOK)) {
		dev_err(&h10cc->pdev->dev, "clear sram error!\n");
		return -ENOMEM;
	}

	return 0;
}

static int load_fw(struct h10cc_phy *h10cc)
{
	int ret;

	ret = memcpy_s(h10cc->reg_base[UPS_PHY] + FW_OFFSET, FW_SZ, h10cc->fw->data, h10cc->fw->size);
	if (unlikely(ret != EOK)) {
		dev_err(&h10cc->pdev->dev, "load firmware to sram error!\n");
		return -ENOMEM;
	}

	return 0;
}

#define USB_ADAPT_FW_OFFSET 0x6000
#define USB_ADAPT_FW_SZ (SZ_1K * 22)
static int load_usb_adapt_fw(struct h10cc_phy *h10cc)
{
	int ret;

	ret = memcpy_s(h10cc->reg_base[UPS_PHY] + USB_ADAPT_FW_OFFSET, USB_ADAPT_FW_SZ, h10cc->usb_adapt_fw->data,
		h10cc->usb_adapt_fw->size);

	if (unlikely(ret != EOK)) {
		dev_err(&h10cc->pdev->dev, "load usb adapt firmware to sram error!\n");
		return -ENOMEM;
	}

	return 0;
}

#define MAX_RETRY_TIMES 1000
#define WAIT_DONE_INTERVAL 30

typedef bool (*is_ok)(struct h10cc_phy *);

static int wait_until(is_ok is_ok, struct h10cc_phy *h10cc)
{
	int count = 0;

	while (count <= MAX_RETRY_TIMES) {
		if (is_ok(h10cc))
			return 0;

		udelay(WAIT_DONE_INTERVAL);
		count++;
	}

	return -ENODEV;
}

static bool pcie_x2lane_done(struct h10cc_phy *h10cc)
{
	return readl(h10cc->reg_base[UPS_PHY] + 0xbf58) == 0x6;
}

static bool usb_x2lane_done(struct h10cc_phy *h10cc)
{
	return readl(h10cc->reg_base[UPS_PHY] + 0xbf58) == 0x6;
}

static bool x1lane_done(struct h10cc_phy *h10cc)
{
	return readl(h10cc->reg_base[AHB_MISC] + 0x364) == 0x3 && readl(h10cc->reg_base[UPS_PHY] + 0xbf58) == 0x6;
}

static int wait_pcie_x2lane_done(struct h10cc_phy *h10cc)
{
	int ret;
	ret = wait_until(pcie_x2lane_done, h10cc);
	if (ret) {
		dev_err(&h10cc->pdev->dev, "wait pcie x2lane done failed\n");
		return ret;
	}

	return 0;
}

static int wait_usb_x2lane_done(struct h10cc_phy *h10cc)
{
	int ret;
	ret = wait_until(usb_x2lane_done, h10cc);
	if (ret) {
		dev_err(&h10cc->pdev->dev, "wait usb x2lane done failed\n");
		return ret;
	}

	return 0;
}

static int wait_x1lane_done(struct h10cc_phy *h10cc)
{
	int ret;
	ret = wait_until(x1lane_done, h10cc);
	if (ret) {
		dev_err(&h10cc->pdev->dev, "wait usb x1lane done failed\n");
		return ret;
	}

	return 0;
}

static int print_x1(struct h10cc_phy *h10cc)
{
	dev_info(&h10cc->pdev->dev, "phy mode pcie x1 lanes\n");
	return 0;
}

static int print_x2(struct h10cc_phy *h10cc)
{
	dev_info(&h10cc->pdev->dev, "phy mode pcie x2 lanes\n");
	return 0;
}

static int print_usb_x2(struct h10cc_phy *h10cc)
{
	dev_info(&h10cc->pdev->dev, "phy mode usb x2 lanes\n");
	return 0;
}

static int print_usb_x1(struct h10cc_phy *h10cc)
{
	dev_info(&h10cc->pdev->dev, "phy mode usb x1 lanes\n");
	return 0;
}

static struct phy_configure_sequence pcie_x1_x2_enable_step1_6[] = {
	// step 1.1-1.2
	{ SET_REG, .set_reg = { AHB_MISC, 0x380, 1, 1, 0x0 } },
	{ SET_REG, .set_reg = { CRG, 0x3a58, 2, 2, 0x1 } },
	{ FUNCTION, .action = wait_1000ns },
	// step 2.1
	{ SET_REG, .set_reg = { AHB_MISC, 0x380, 0, 0, 0x0 } },
	{ SET_REG, .set_reg = { CRG, 0x3a58, 3, 3, 0x1 } },
	{ SET_REG, .set_reg = { CRG, 0x3a58, 22, 22, 0x1 } },
	{ SET_REG, .set_reg = { AHB_MISC, 0x380, 1, 1, 0x1 } },
	{ SET_REG, .set_reg = { CRG, 0x3a58, 8, 9, 0x3 } },
	{ SET_REG, .set_reg = { CRG, 0x3a58, 4, 4, 0x1 } },
	{ SET_REG, .set_reg = { AHB_MISC, 0x370, 1, 1, 0x0 } },
	{ SET_REG, .set_reg = { CRG, 0x3a58, 3, 3, 0x0 } },
	{ FUNCTION, .action = wait_2000ns },
	{ SET_REG, .set_reg = { AHB_MISC, 0x380, 0, 0, 0x1 } },
	{ SET_REG, .set_reg = { CRG, 0x3a58, 2, 2, 0x0 } },
	// step 2.2
	{ SET_REG, .set_reg = { CRG, 0x3a58, 12, 13, 0x1 } },
	{ SET_REG, .set_reg = { CRG, 0x3a58, 16, 17, 0x1 } },
	{ SET_REG, .set_reg = { CRG, 0x3a58, 5, 6, 0x3 } },
	{ FUNCTION, .action = wait_1000ns },
	// step 3.
	{ SET_REG, .set_reg = { AHB_MISC, 0x368, 2, 3, 0x2 } },
	{ SET_REG, .set_reg = { AHB_MISC, 0x370, 1, 1, 0x1 } },
	{ FUNCTION, .action = clear_sram },
	// step 3.1
	{ SET_REG, .set_reg = { UPS_PHY, 0x70, 3, 3, 0x0 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x70, 1, 1, 0x0 } },
	{ FUNCTION, .action = load_fw },
	{ SET_REG, .set_reg = { AHB_MISC, 0x370, 1, 1, 0x0 } },
	// step 4
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf50, 0, 31, 0x8300F024 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf54, 0, 31, 0x020A2CC0 } },
	// step 5
	{ SET_REG, .set_reg = { UPS_PHY, 0x30, 0, 2, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x214, 0, 0, 0x1 } },
	// step 5.7-5.8
	{ SET_REG, .set_reg = { UPS_PHY, 0x5c, 24, 31, 0x0 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x48, 18, 23, 0x0 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xc, 0, 11, 0x0 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xc, 12, 12, 0x1 } },
	// step 5.9
	{ FUNCTION, .action = wait_pcie_x2lane_done },
	// step 6
	{ SET_REG, .set_reg = { UPS_PHY, 0x2090, 0, 17, 0x2 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x2290, 0, 17, 0x2 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x40a8, 31, 31, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x42a8, 31, 31, 0x1 } },
	{ SEQUENCE_END },
};

static struct phy_configure_sequence usb_port1_enable_step1_5[] = {

	// step 1.1-1.2
	{ SET_REG, .set_reg = { AHB_MISC, 0x380, 1, 1, 0x0 } },
	{ SET_REG, .set_reg = { CRG, 0x394c, 2, 2, 0x1 } },
	{ FUNCTION, .action = wait_1000ns },
	// step 2.1
	{ SET_REG, .set_reg = { AHB_MISC, 0x380, 0, 0, 0x0 } },
	{ SET_REG, .set_reg = { CRG, 0x394c, 3, 3, 0x1 } },
	{ SET_REG, .set_reg = { CRG, 0x394c, 22, 22, 0x1 } },
	{ SET_REG, .set_reg = { AHB_MISC, 0x380, 1, 1, 0x1 } },
	{ SET_REG, .set_reg = { CRG, 0x394c, 8, 9, 0x3 } },
	{ SET_REG, .set_reg = { CRG, 0x394c, 4, 4, 0x1 } },
	{ SET_REG, .set_reg = { AHB_MISC, 0x370, 1, 1, 0x0 } },
	{ SET_REG, .set_reg = { CRG, 0x394c, 3, 3, 0x0 } },
	{ FUNCTION, .action = wait_2000ns },
	{ SET_REG, .set_reg = { AHB_MISC, 0x380, 0, 0, 0x1 } },
	{ SET_REG, .set_reg = { CRG, 0x394c, 2, 2, 0x0 } },
	// step 2.2
	{ SET_REG, .set_reg = { CRG, 0x394c, 12, 13, 0x0 } },
	{ SET_REG, .set_reg = { CRG, 0x394c, 16, 17, 0x1 } },
	{ SET_REG, .set_reg = { CRG, 0x394c, 5, 6, 0x3 } },
	{ FUNCTION, .action = wait_1000ns },
	// step 3.
	{ SET_REG, .set_reg = { AHB_MISC, 0x368, 2, 3, 0x2 } },
	{ SET_REG, .set_reg = { AHB_MISC, 0x370, 1, 1, 0x1 } },
	{ FUNCTION, .action = clear_sram },
	// step 3.1
	{ SET_REG, .set_reg = { UPS_PHY, 0x70, 3, 3, 0x0 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x70, 1, 1, 0x0 } },
	{ FUNCTION, .action = load_fw },
	{ SET_REG, .set_reg = { AHB_MISC, 0x370, 1, 1, 0x0 } },
	// step 4
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf50, 0, 31, 0x8300F024 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf54, 0, 31, 0x020A2CC0 } },
	// step 5
	{ SET_REG, .set_reg = { UPS_PHY, 0x30, 0, 2, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x214, 0, 0, 0x1 } },
	// step 5.6
	{ SET_REG, .set_reg = { CRG, 0x3948, 11, 14, 0xf } },
	{ SET_REG, .set_reg = { CRG, 0x3948, 2, 3, 0x0 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0xc, 8, 10, 0x0 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0xc, 3, 5, 0x0 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x30, 17, 22, 0x0 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x4, 11, 11, 0x1 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x4, 9, 9, 0x1 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x4, 7, 7, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x34, 8, 15, 0xff } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x34, 0, 7, 0xff } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x38, 10, 17, 0xff } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x38, 2, 9, 0xff } },
	{ SET_REG, .set_reg = { AHB_MISC, 0x384, 11, 12, 0x3 } },
	// step 5.8
	{ SET_REG, .set_reg = { UPS_PHY, 0xc, 0, 11, 0x0 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xc, 12, 12, 0x1 } },
	// step 5.9
	{ FUNCTION, .action = wait_usb_x2lane_done },
	// step 5_add
	{ FUNCTION, .action = load_usb_adapt_fw },
	{ SET_REG, .set_reg = { UPS_PHY, 0xc, 0, 11, 0x600 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xc, 12, 12, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf3c, 0, 31, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf20, 0, 31, 0x301 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf24, 0, 31, 0xa1000000 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf28, 0, 31, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf00, 0, 31, 0x301 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf04, 0, 31, 0xa1000000 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf08, 0, 31, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x70, 3, 3, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x70, 1, 1, 0x1 } },

	{ SEQUENCE_END },
};

static struct phy_configure_sequence usb_port0_enable[] = {
	// step 1.1-1.2
	{ SET_REG, .set_reg = { AHB_MISC, 0x36c, 2, 2, 0x0 } },
	{ SET_REG, .set_reg = { CRG, 0x3944, 2, 2, 0x1 } },
	{ FUNCTION, .action = wait_1000ns },
	// step 2.1
	{ SET_REG, .set_reg = { AHB_MISC, 0x36c, 0, 0, 0x0 } },
	{ SET_REG, .set_reg = { CRG, 0x3944, 3, 3, 0x1 } },
	{ SET_REG, .set_reg = { CRG, 0x3944, 22, 22, 0x1 } },
	{ SET_REG, .set_reg = { AHB_MISC, 0x36c, 2, 2, 0x1 } },
	{ SET_REG, .set_reg = { CRG, 0x3944, 8, 9, 0x3 } },
	{ SET_REG, .set_reg = { CRG, 0x3944, 4, 4, 0x1 } },
	{ SET_REG, .set_reg = { AHB_MISC, 0x36c, 1, 1, 0x0 } },
	{ SET_REG, .set_reg = { CRG, 0x3944, 3, 3, 0x0 } },
	{ FUNCTION, .action = wait_2000ns },
	{ SET_REG, .set_reg = { AHB_MISC, 0x36c, 0, 0, 0x1 } },
	{ SET_REG, .set_reg = { CRG, 0x3944, 2, 2, 0x0 } },
	// step 2.2
	{ SET_REG, .set_reg = { CRG, 0x3944, 12, 13, 0x0 } },
	{ SET_REG, .set_reg = { CRG, 0x3944, 5, 5, 0x1 } },
	{ FUNCTION, .action = wait_1000ns },
	// step 3.
	{ SET_REG, .set_reg = { AHB_MISC, 0x36c, 1, 1, 0x1 } },
	{ FUNCTION, .action = clear_sram },
	// step 3.1
	{ SET_REG, .set_reg = { UPS_PHY, 0x70, 3, 3, 0x0 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x70, 1, 1, 0x0 } },
	{ FUNCTION, .action = load_fw },
	{ SET_REG, .set_reg = { AHB_MISC, 0x36c, 1, 1, 0x0 } },
	// step 4
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf50, 0, 31, 0x8300F024 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf54, 0, 31, 0x10A1EE0 } },
	// step 5
	{ SET_REG, .set_reg = { UPS_PHY, 0x30, 0, 2, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x214, 0, 0, 0x1 } },
	// step 5.6
	{ SET_REG, .set_reg = { CRG, 0x3940, 11, 14, 0xf } },
	{ SET_REG, .set_reg = { CRG, 0x3940, 2, 3, 0x0 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0xc, 8, 10, 0x0 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0xc, 3, 5, 0x0 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x30, 17, 22, 0x0 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x4, 11, 11, 0x1 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x4, 9, 9, 0x1 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x4, 7, 7, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x34, 8, 15, 0xff } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x34, 0, 7, 0xff } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x38, 10, 17, 0xff } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x38, 2, 9, 0xff } },
	// step 5.8
	{ SET_REG, .set_reg = { UPS_PHY, 0xc, 0, 11, 0x0 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xc, 12, 12, 0x1 } },
	{ FUNCTION, .action = wait_x1lane_done },
	// step 5_add
	{ FUNCTION, .action = load_usb_adapt_fw },
	{ SET_REG, .set_reg = { UPS_PHY, 0xc, 0, 11, 0x600 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xc, 12, 12, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf3c, 0, 31, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf20, 0, 31, 0x301 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf24, 0, 31, 0xa1000000 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0xbf28, 0, 31, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x70, 3, 3, 0x1 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x70, 1, 1, 0x1 } },
	// step 6
	{ SET_REG, .set_reg = { UPS_PHY, 0x2090, 0, 17, 0x2 } },
	// todo
	{ SET_REG, .set_reg = { UPS_PHY, 0x2090, 0, 17, 0x45c0 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x40a8, 31, 31, 0x1 } },
	{ FUNCTION, .action = print_usb_x1 },
	{ SEQUENCE_END },
};

static struct phy_configure_sequence usb_pcs_enable[] = {
	// step 1
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x30, 23, 23, 0x1 } },
	// step 2
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0xc, 8, 10, 0x0 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0xc, 3, 5, 0x0 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x30, 17, 22, 0x0 } },
	// step 3
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x80, 0, 17, 0x0600 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x84, 0, 17, 0x45c0 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x88, 0, 17, 0x6480 } },
	// step 4
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x4, 11, 11, 0x1 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x4, 9, 9, 0x1 } },
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x4, 7, 7, 0x1 } },
	// step 5
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x30, 23, 23, 0x0 } },
	// step 6
	{ FUNCTION, .action = wait_2000ns },
	// step 7
	{ SET_REG, .set_reg = { USB3_CTRL_PCS, 0x14, 0, 15, 0xFFFF } },

	{ SEQUENCE_END },
};

static struct phy_configure_sequence pcie_x2_step6[] = {
	{ FUNCTION, .action = print_x2 },
	{ SEQUENCE_END },
};

static struct phy_configure_sequence pcie_x1_step6[] = {
	{ SET_REG, .set_reg = { AHB_MISC, 0x384, 4, 7, 0xC } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x3c, 24, 27, 0xC } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x34, 1, 1, 0x0 } },
	{ FUNCTION, .action = print_x1 },
	{ SEQUENCE_END },
};

static struct phy_configure_sequence usb_port1_step6[] = {
	{ SET_REG, .set_reg = { UPS_PHY, 0x2090, 0, 17, 0x2 } },
	{ SET_REG, .set_reg = { UPS_PHY, 0x40a8, 31, 31, 0x1 } },
	{ SET_REG, .set_reg = { AHB_MISC, 0x384, 4, 7, 0xC } },
	{ FUNCTION, .action = print_usb_x2 },
	{ SEQUENCE_END },
};

static int execute_sequence(struct phy_configure_sequence *sequence,
			    struct h10cc_phy *h10cc)
{
	int i = 0;
	while (sequence[i].type != SEQUENCE_END) {
		dev_dbg(&h10cc->pdev->dev, "cfg step : %d\n", i);
		switch (sequence[i].type) {
		case FUNCTION: {
			int ret;
			ret = sequence[i].action(h10cc);
			if (ret != 0)
				return ret;
		} break;
		case SET_REG:
			h10cc_setbits(sequence[i].set_reg.base,
				      sequence[i].set_reg.offset,
				      sequence[i].set_reg.start_bit,
				      sequence[i].set_reg.end_bit,
				      sequence[i].set_reg.val, h10cc);
			break;
		default:
			dev_err(&h10cc->pdev->dev,
				"h10cc driver internal error!\n");
			return -ENODEV;
		}
		i++;
	}

	return 0;
}

#define STAGE_NUM 2
#define UPS_MODE_NUM 3

#define STAGE_ONE 0
#define STAGE_TWO 1

static int h10cc_x2phy_config_sequence(struct h10cc_phy *h10cc)
{
	int ret;

	// To reuse the configuration as much as possible,
	// the configuration process is divided into two steps.
	struct phy_configure_sequence
		*phy_mode_mapped_to_sequence[UPS_MODE_NUM][STAGE_NUM] = {
			[PCIE_X2] = { pcie_x1_x2_enable_step1_6,
				      pcie_x2_step6 },
			[PCIE_X1] = { pcie_x1_x2_enable_step1_6,
				      pcie_x1_step6 },
			[USB_PORT1] = { usb_port1_enable_step1_5,
					usb_port1_step6 }
		};

	enum h10cc_phy_mode phy_mode = h10cc->phy_mode;

	ret = execute_sequence(phy_mode_mapped_to_sequence[phy_mode][STAGE_ONE],
			       h10cc);
	if (ret)
		return ret;

	ret = execute_sequence(phy_mode_mapped_to_sequence[phy_mode][STAGE_TWO],
			       h10cc);
	if (ret)
		return ret;

	return 0;
}

static int h10cc_x2_power_on(struct phy *phy)
{
	int ret;
	struct h10cc_phy *h10cc = phy_get_drvdata(phy);

	ret = h10cc_x2phy_config_sequence(h10cc);
	if (ret)
		return ret;

	if (h10cc->phy_mode == USB_PORT1)
		return execute_sequence(usb_pcs_enable, h10cc);

	return 0;
}

static struct phy_configure_sequence x2phy_off_sequence[] = {
	{ SET_REG, .set_reg = { AHB_MISC, 0x380, 1, 1, 0x0 } },
	{ SET_REG, .set_reg = { AHB_MISC, 0x36c, 2, 2, 0x0 } },
	{ SET_REG, .set_reg = { CRG, 0x3944, 2, 2, 0x1 } },
	{ FUNCTION, .action = wait_1000ns },
	{ .type = SEQUENCE_END },
};

static int h10cc_x2_power_off(struct phy *phy)
{
	struct h10cc_phy *h10cc = phy_get_drvdata(phy);

	dev_dbg(&phy->dev, "port power off\n");

	return execute_sequence(x2phy_off_sequence, h10cc);
}

static int h10cc_x1_power_on(struct phy *phy)
{
	int ret;
	struct h10cc_phy *h10cc = phy_get_drvdata(phy);

	dev_dbg(&phy->dev, "port power on\n");

	ret = execute_sequence(usb_port0_enable, h10cc);
	if (ret)
		return ret;

	ret = execute_sequence(usb_pcs_enable, h10cc);
	if (ret)
		return ret;

	return 0;
}

static struct phy_configure_sequence x1phy_off_sequence[] = {
	{ SET_REG, .set_reg = { AHB_MISC, 0x36c, 2, 2, 0x0 } },
	{ SET_REG, .set_reg = { CRG, 0x3944, 2, 2, 0x1 } },
	{ FUNCTION, .action = wait_1000ns },
	{ .type = SEQUENCE_END },
};

static int h10cc_x1_power_off(struct phy *phy)
{
	struct h10cc_phy *h10cc = phy_get_drvdata(phy);
	dev_dbg(&phy->dev, "port power off\n");

	return execute_sequence(x1phy_off_sequence, h10cc);
}

static const struct phy_ops h10cc_x2_phy_ops = {
	.power_on = h10cc_x2_power_on,
	.power_off = h10cc_x2_power_off,
	.owner = THIS_MODULE,
};

static const struct phy_ops h10cc_x1_phy_ops = {
	.power_on = h10cc_x1_power_on,
	.power_off = h10cc_x1_power_off,
	.owner = THIS_MODULE,
};

static long h10cc_get_of_prop(struct h10cc_phy *phy)
{
	struct resource *res;
	struct platform_device *pdev = phy->pdev;
	int i;

	for (i = 0; i < REG_BASE_NUM; i++) {
		res = platform_get_resource_byname(
			pdev, IORESOURCE_MEM, h10cc_reg_names[i]);
		if (unlikely(IS_ERR_OR_NULL(res))) {
			dev_err(&pdev->dev, "Invalid mem resource %s.\n", h10cc_reg_names[i]);
			return -ENOMEM;
		}

		phy->reg_base[i] = devm_ioremap(&pdev->dev, res->start, resource_size(res));
		if (unlikely(IS_ERR_OR_NULL(phy->reg_base[i]))) {
			dev_err(&pdev->dev, "failed map mem resource %s.\n", h10cc_reg_names[i]);
			return -ENOMEM;
		}

		dev_info(&pdev->dev, "reg name: %s, reg virt base: %lx\n", h10cc_reg_names[i], (unsigned long)phy->reg_base[i]);
	}

	return 0;
}

static enum h10cc_phy_mode get_phy_mode(struct h10cc_phy *h10cc)
{
	u32 val = h10cc_getbits(SYS_CTRL_REG, 0x18, 16, 17, h10cc);
	if (unlikely(val >= INVALID_PHY_MODE))
		return INVALID_PHY_MODE;

	return val;
}

static struct phy *phy_xlate(struct device *dev,
					struct of_phandle_args *args)
{
	return dev_get_drvdata(dev);
}


static int h10cc_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct phy *phy;
	int ret;
	const char *fw_name;
	struct phy_provider *provider;

	struct h10cc_phy *h10cc = devm_kzalloc(dev, sizeof(*h10cc), GFP_KERNEL);
	if (!h10cc) {
		dev_err(dev, "failed to alloc memory\n");
		return -ENOMEM;
	}

	h10cc->pdev = pdev;

	h10cc->pri = (struct h10cc_phy_pri *)of_device_get_match_data(dev);
	if (h10cc->pri == NULL) {
		dev_err(dev, "internal error, invalid match data!\n");
		return -ENOENT;
	}

	ret = h10cc_get_of_prop(h10cc);
	if (ret != 0) {
		devm_kfree(dev, h10cc);
		return ret;
	}

	h10cc->phy_mode = get_phy_mode(h10cc);
	if (unlikely(h10cc->phy_mode == INVALID_PHY_MODE)) {
		dev_err(dev, "h10cc phy mode invalid, mode_num %d!\n",
			h10cc->phy_mode);
		return -ENODEV;
	}

	if (h10cc->pri->type == X1PHY || h10cc->phy_mode == USB_PORT1)
		fw_name = usb_fw_name;
	else
		fw_name = pcie_fw_name;

	ret = request_firmware_direct(&h10cc->fw, fw_name, dev);
	if (ret < 0) {
		dev_err(dev, "h10cc get %s firmware error!\n", fw_name);
		return -ENOENT;
	}

	ret = request_firmware_direct(&h10cc->usb_adapt_fw, usb_adapt_fw_name, dev);
	if (ret < 0) {
		dev_err(dev, "h10cc get %s firmware error!\n", fw_name);
		return -ENOENT;
	}

	phy = devm_phy_create(dev, NULL, h10cc->pri->ops);
	if (unlikely(IS_ERR_OR_NULL(phy))) {
		dev_err(dev, "failed to create PHY\n");
		return -ENOMEM;
	}

	phy_set_drvdata(phy, h10cc);

	platform_set_drvdata(pdev, phy);

	provider = devm_of_phy_provider_register(dev, phy_xlate);
	if (IS_ERR(provider)) {
		return PTR_ERR(provider);
	}

	printk(KERN_INFO "h10cc probed\n");
	return 0;
}

static int __exit h10cc_remove(struct platform_device *pdev)
{
	return 0;
}

static struct h10cc_phy_pri x1phy_pri = {
	.type = X1PHY,
	.ops = &h10cc_x1_phy_ops,
};

static struct h10cc_phy_pri x2phy_pri = {
	.type = X2PHY,
	.ops = &h10cc_x2_phy_ops,
};

static const struct of_device_id h10cc_match[] = {
	{ .compatible = "vendor,h10cc-phy-x1", .data = &x1phy_pri },
	{ .compatible = "vendor,h10cc-phy-x2", .data = &x2phy_pri },
	{}
};
MODULE_DEVICE_TABLE(of, h10cc_match);

static struct platform_driver h10cc_driver = {
	.probe		= h10cc_probe,
	.remove		= h10cc_remove,
	.driver		= {
		.name	= "h10cc-phy",
		.of_match_table = h10cc_match,
	},
};
module_platform_driver(h10cc_driver);

MODULE_AUTHOR("BSP");
MODULE_DESCRIPTION("Vendor H10CC PHY driver");
MODULE_LICENSE("GPL v2");
