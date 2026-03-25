/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2023. All rights reserved.
 */

#include <linux/clk.h>
#include <linux/reset.h>
#include <linux/delay.h>
#include <linux/of_platform.h>
#include <linux/phy/phy.h>
#include <linux/platform_device.h>

struct vendor_usb2phy {
	int	port_id;
	void __iomem *phy_base;
	void __iomem *u2phy_otp_trim;
	void __iomem *u2phy_misc_trim;

	struct clk_bulk_data *clks;
	int num_clocks;

	struct reset_control *usb2_phy_apb_reset;
	struct reset_control *usb2_phy_reset;
};

#define OTP_USB2_PHY0_EXCEPT_RES_TRIM_SEL_MASK	 (0x1 << 30)
#define OTP_USB2_PHY0_EXCEPT_RES_TRIM_SEL_OFFSET 30
#define MISC_USB2_PHY0_TRIM_SEL_FROM_TOP_OFFSET 20

static void usb2_phy0_config(struct vendor_usb2phy *usb2phy)
{
	u32 reg_val;
	u32 otp_val;

	otp_val = readl(usb2phy->u2phy_otp_trim);
	otp_val = (otp_val & OTP_USB2_PHY0_EXCEPT_RES_TRIM_SEL_MASK) >>
		  OTP_USB2_PHY0_EXCEPT_RES_TRIM_SEL_OFFSET;

	reg_val = readl(usb2phy->u2phy_misc_trim);
	reg_val &= ~(0x1 << MISC_USB2_PHY0_TRIM_SEL_FROM_TOP_OFFSET);
	reg_val |= (otp_val << MISC_USB2_PHY0_TRIM_SEL_FROM_TOP_OFFSET);
	writel(reg_val, usb2phy->u2phy_misc_trim);
	printk(KERN_INFO "phy0 trim %d.\n", otp_val);
}

#define OTP_USB2_PHY1_RES_TRIM_MASK	 (0x1F << 11)
#define OTP_USB2_PHY1_RES_TRIM_OFFSET 11
#define USB2_PHY_ANA_CFG2_REG_OFFSET	8
#define USB2_PHY_RG_RT_TRIM_OFFSET		8
#define USB2_PHY_RG_RT_TRIM_MASK	0x1F

static void usb2_phy1_config(struct vendor_usb2phy *usb2phy)
{
	u32 reg_val;
	u32 otp_val;

	otp_val = readl(usb2phy->u2phy_otp_trim);
	otp_val = (otp_val & OTP_USB2_PHY1_RES_TRIM_MASK) >>
		  OTP_USB2_PHY1_RES_TRIM_OFFSET;
	if (otp_val != 0) {
		reg_val = readl(usb2phy->phy_base + USB2_PHY_ANA_CFG2_REG_OFFSET);
		reg_val &= ~(USB2_PHY_RG_RT_TRIM_MASK << USB2_PHY_RG_RT_TRIM_OFFSET);
		reg_val |= (otp_val << USB2_PHY_RG_RT_TRIM_OFFSET);
		writel(reg_val, usb2phy->phy_base + USB2_PHY_ANA_CFG2_REG_OFFSET);
	}
	printk(KERN_INFO "phy1 trim %d.\n", otp_val);
}

#define USB2_PHY_RG_HSTX_DEEN_ADDR_OFFSET	0x0
#define USB2_PHY_RG_HSTX_DEEN_OFFSET	5
#define USB2_PHY_RG_HSTX_DEEN_MASK	0x1
#define USB2_PHY_RG_HSTX_DEEN_VAL	0x1

#define USB2_PHY_RG_HSTX_DE_ADDR_OFFSET	0x0
#define USB2_PHY_RG_HSTX_DE_OFFSET	8
#define USB2_PHY_RG_HSTX_DE_MASK	0xF
#define USB2_PHY_RG_HSTX_DE_VAL	0x4

#define USB2_PHY_RG_PLL_ICP_CTRL_ADDR_OFFSET	0x4
#define USB2_PHY_RG_PLL_ICP_CTRL_OFFSET	24
#define USB2_PHY_RG_PLL_ICP_CTRL_MASK	0xF
#define USB2_PHY_RG_PLL_ICP_CTRL_VAL	0xA

#define USB2_PHY_RG_VDISCREF_SEL_ADDR_OFFSET	0x8
#define USB2_PHY_RG_VDISCREF_SEL_OFFSET	16
#define USB2_PHY_RG_VDISCREF_SEL_MASK	0x7
#define USB2_PHY_RG_VDISCREF_SEL_VAL	0x4

#define USB2_PHY_RE_TEST_TX_ADDR_OFFSET	0x8
#define USB2_PHY_RE_TEST_TX_OFFSET	21
#define USB2_PHY_RE_TEST_TX_MASK	0x1
#define USB2_PHY_RE_TEST_TX_VAL	0x1

#define USB2_PHY_RG_TEST_ATOP_ADDR_OFFSET	0xC
#define USB2_PHY_RG_TEST_ATOP_OFFSET	31
#define USB2_PHY_RG_TEST_ATOP_MASK	0x1
#define USB2_PHY_RG_TEST_ATOP_VAL	0x1

#define USB2_PHY_RG_ANA_RESV_ADDR_OFFSET	0x408
#define USB2_PHY_RG_ANA_RESV_OFFSET	0
#define USB2_PHY_RG_ANA_RESV_MASK	0x7
#define USB2_PHY_RG_ANA_RESV_VAL	0x7

static void usb2_phy_hardware_related_optimize(struct vendor_usb2phy *usb2phy)
{
	/* Deemphasis adjustment enabled, [5] bit set to 1'b1 */
	u32 reg_val = readl(usb2phy->phy_base + USB2_PHY_RG_HSTX_DEEN_ADDR_OFFSET);
	reg_val &= ~(USB2_PHY_RG_HSTX_DEEN_MASK << USB2_PHY_RG_HSTX_DEEN_OFFSET);
	reg_val |= (USB2_PHY_RG_HSTX_DEEN_VAL << USB2_PHY_RG_HSTX_DEEN_OFFSET);
	writel(reg_val, usb2phy->phy_base + USB2_PHY_RG_HSTX_DEEN_ADDR_OFFSET);

	/* Deemphasis intensity optimization, [11:8] bit set to 4'b0100 */
	reg_val = readl(usb2phy->phy_base + USB2_PHY_RG_HSTX_DE_ADDR_OFFSET);
	reg_val &= ~(USB2_PHY_RG_HSTX_DE_MASK << USB2_PHY_RG_HSTX_DE_OFFSET);
	reg_val |= (USB2_PHY_RG_HSTX_DE_VAL << USB2_PHY_RG_HSTX_DE_OFFSET);
	writel(reg_val, usb2phy->phy_base + USB2_PHY_RG_HSTX_DE_ADDR_OFFSET);

	/* rg_pll_icp_ctrl resolve HS TXPLL jitter, [27:24] bit set to 4'b1010 */
	reg_val = readl(usb2phy->phy_base + USB2_PHY_RG_PLL_ICP_CTRL_ADDR_OFFSET);
	reg_val &= ~(USB2_PHY_RG_PLL_ICP_CTRL_MASK << USB2_PHY_RG_PLL_ICP_CTRL_OFFSET);
	reg_val |= (USB2_PHY_RG_PLL_ICP_CTRL_VAL << USB2_PHY_RG_PLL_ICP_CTRL_OFFSET);
	writel(reg_val, usb2phy->phy_base + USB2_PHY_RG_PLL_ICP_CTRL_ADDR_OFFSET);

	/* Disconnect vref optimization, [18:16] bit set to 3'b100 */
	reg_val = readl(usb2phy->phy_base + USB2_PHY_RG_VDISCREF_SEL_ADDR_OFFSET);
	reg_val &= ~(USB2_PHY_RG_VDISCREF_SEL_MASK << USB2_PHY_RG_VDISCREF_SEL_OFFSET);
	reg_val |= (USB2_PHY_RG_VDISCREF_SEL_VAL << USB2_PHY_RG_VDISCREF_SEL_OFFSET);
	writel(reg_val, usb2phy->phy_base + USB2_PHY_RG_VDISCREF_SEL_ADDR_OFFSET);

	/* Deemphasis half-bit adjustment enable, [21] bit set to 1'b1 */
	reg_val = readl(usb2phy->phy_base + USB2_PHY_RE_TEST_TX_ADDR_OFFSET);
	reg_val &= ~(USB2_PHY_RE_TEST_TX_MASK << USB2_PHY_RE_TEST_TX_OFFSET);
	reg_val |= (USB2_PHY_RE_TEST_TX_VAL << USB2_PHY_RE_TEST_TX_OFFSET);
	writel(reg_val, usb2phy->phy_base + USB2_PHY_RE_TEST_TX_ADDR_OFFSET);

	/* EOP width optimization, [31] bit set to 1'b1 */
	reg_val = readl(usb2phy->phy_base + USB2_PHY_RG_TEST_ATOP_ADDR_OFFSET);
	reg_val &= ~(USB2_PHY_RG_TEST_ATOP_MASK << USB2_PHY_RG_TEST_ATOP_OFFSET);
	reg_val |= (USB2_PHY_RG_TEST_ATOP_VAL << USB2_PHY_RG_TEST_ATOP_OFFSET);
	writel(reg_val, usb2phy->phy_base + USB2_PHY_RG_TEST_ATOP_ADDR_OFFSET);

	/* HS PLL LPF optimization, [2:0] bit set to 3'b111 */
	reg_val = readl(usb2phy->phy_base + USB2_PHY_RG_ANA_RESV_ADDR_OFFSET);
	reg_val &= ~(USB2_PHY_RG_ANA_RESV_MASK << USB2_PHY_RG_ANA_RESV_OFFSET);
	reg_val |= (USB2_PHY_RG_ANA_RESV_VAL << USB2_PHY_RG_ANA_RESV_OFFSET);
	writel(reg_val, usb2phy->phy_base + USB2_PHY_RG_ANA_RESV_ADDR_OFFSET);
}

static void usb2_phy_config(struct phy *phy)
{
	struct vendor_usb2phy *usb2phy = phy_get_drvdata(phy);

	if ((!usb2phy->phy_base) || (!usb2phy->u2phy_otp_trim)) {
		printk(KERN_ERR "usb2.0 phy reg addr is null!\n");
		return;
	}

	usb2_phy_hardware_related_optimize(usb2phy);

	if (usb2phy->port_id == 0) {
		if (!usb2phy->u2phy_misc_trim) {
			printk(KERN_ERR "usb2.0 phy misc reg addr is null!\n");
			return;
		}
		usb2_phy0_config(usb2phy);
	} else if (usb2phy->port_id == 1) {
		usb2_phy1_config(usb2phy);
	}

	return;
}

#define DELAY_TIME_20 20

static int vendor_usb2phy_power_on(struct phy *phy)
{
	struct vendor_usb2phy *usb2phy = phy_get_drvdata(phy);
	int ret;

	dev_dbg(&phy->dev, "phy power on\n");

	ret = reset_control_deassert(usb2phy->usb2_phy_apb_reset);
	if (ret) {
		dev_err(&phy->dev, "failed to deassert resets, err=%d\n", ret);
		return ret;
	}
	udelay(DELAY_TIME_20);

	ret = clk_bulk_prepare_enable(usb2phy->num_clocks, usb2phy->clks);
	if (ret) {
		dev_err(&phy->dev, "clk_bulk_prepare_enable err!\n");
	}
	udelay(DELAY_TIME_20);

	ret = reset_control_deassert(usb2phy->usb2_phy_reset);
	if (ret) {
		dev_err(&phy->dev, "failed to deassert resets, err=%d\n", ret);
		return ret;
	}

	usb2_phy_config(phy);

	return ret;
}

static int vendor_usb2phy_power_off(struct phy *phy)
{
	struct vendor_usb2phy *usb2phy = phy_get_drvdata(phy);

	dev_dbg(&phy->dev, "port power off\n");

	clk_bulk_disable_unprepare(usb2phy->num_clocks, usb2phy->clks);

	return 0;
}

static const struct phy_ops vendor_usb2phy_ops = {
	.power_on	= vendor_usb2phy_power_on,
	.power_off	= vendor_usb2phy_power_off,
	.owner		= THIS_MODULE,
};

static long usb2phy_get_properties(struct platform_device *pdev,
	struct vendor_usb2phy *usb2phy)
{
	const struct of_device_id *match;
	struct device *dev = &pdev->dev;
	struct resource *res;
	int ret;

	match = of_match_device(dev->driver->of_match_table, dev);
	if (!match) {
		dev_err(dev, "phy configs are not assigned!\n");
		return -EINVAL;
	}

	if (!dev->parent || !dev->parent->of_node) {
		dev_err(dev, "phy parent is null!\n");
		return -EINVAL;
	}

	usb2phy->phy_base = devm_platform_ioremap_resource_byname(pdev, "u2_phy");
	if (IS_ERR_OR_NULL(usb2phy->phy_base)) {
		dev_err(dev, "the u2_phy reg property is not assigned!\n");
		return PTR_ERR(usb2phy->phy_base);
	}

	usb2phy->u2phy_otp_trim = devm_platform_ioremap_resource_byname(pdev, "otp_trim");
	if (IS_ERR_OR_NULL(usb2phy->u2phy_otp_trim)) {
		dev_err(dev, "the otp_trim reg property is not assigned!\n");
		return PTR_ERR(usb2phy->u2phy_otp_trim);
	}

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "misc_trim");
	if (res) {
		usb2phy->u2phy_misc_trim = devm_ioremap_resource(dev, res);
		if (IS_ERR_OR_NULL(usb2phy->u2phy_misc_trim)) {
			dev_err(dev, "the u2phy_misc_trim reg property is not assigned!\n");
			usb2phy->u2phy_misc_trim = NULL;
			return PTR_ERR(usb2phy->u2phy_misc_trim);
		}
	} else {
		usb2phy->u2phy_misc_trim = NULL;
	}

	ret = devm_clk_bulk_get_all(dev, &usb2phy->clks);
	if (ret < 0) {
		dev_err(dev, "devm_clk_bulk_get_all err!\n");
		return ret;
	}
	usb2phy->num_clocks = ret;

	usb2phy->usb2_phy_apb_reset = devm_reset_control_get(dev, "phy_apb_reset");
	if (IS_ERR_OR_NULL(usb2phy->usb2_phy_apb_reset)) {
		dev_err(dev, "usb2_phy_apb_reset is not in dts!\n");
		return PTR_ERR(usb2phy->usb2_phy_apb_reset);
	}

	usb2phy->usb2_phy_reset = devm_reset_control_get(dev, "phy_reset");
	if (IS_ERR_OR_NULL(usb2phy->usb2_phy_reset)) {
		dev_err(dev, "usb2_phy_reset is not in dts!\n");
		return PTR_ERR(usb2phy->usb2_phy_reset);
	}

	return 0;
}

static struct phy *usb2_phy_xlate(struct device *dev,
					struct of_phandle_args *args)
{
	struct phy *phy = dev_get_drvdata(dev);
	struct vendor_usb2phy *usb2phy;

	if (IS_ERR_OR_NULL(phy)) {
		dev_err(dev, "phy address is error or null.\n");
		return ERR_PTR(-ENODEV);
	}

	if (args->args_count != 1) {
		dev_err(dev, "phy args count error.\n");
		return ERR_PTR(-EINVAL);
	}

	usb2phy = phy_get_drvdata(phy);
	if (!usb2phy) {
		dev_err(dev, "usb2.0 phy data is null.\n");
	}
	usb2phy->port_id = args->args[0];
	printk(KERN_INFO "PHY port_id=%d\n", usb2phy->port_id);

	return phy;
}

static int vendor_usb2phy_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct phy_provider *provider;
	struct vendor_usb2phy *usb2phy;
	struct phy *phy;
	int ret;

	usb2phy = devm_kzalloc(dev, sizeof(*usb2phy), GFP_KERNEL);
	if (!usb2phy)
		return -ENOMEM;

	ret = usb2phy_get_properties(pdev, usb2phy);
	if (ret != 0)
		return ret;

	phy = devm_phy_create(dev, NULL, &vendor_usb2phy_ops);
	if (IS_ERR(phy)) {
		dev_err(dev, "failed to create PHY, %ld\n", PTR_ERR(phy));
		return PTR_ERR(phy);
	}

	phy_set_drvdata(phy, usb2phy);
	dev_set_drvdata(dev, phy);

	provider = devm_of_phy_provider_register(dev, usb2_phy_xlate);
	if (IS_ERR(provider)) {
		dev_err(dev, "failed to register phy provider!\n");
		return PTR_ERR(provider);
	}

	printk(KERN_INFO "vendor_usb2phy_probe OK.\n");
	return ret;
}

static int __exit vendor_usb2phy_remove(struct platform_device *pdev)
{
	return 0;
}

static const struct of_device_id vendor_usb2phy_dt_match[] = {
	{ .compatible = "vendor,hi3511cv100_usb2phy"},
	{}
};
MODULE_DEVICE_TABLE(of, vendor_usb2phy_dt_match);

static struct platform_driver vendor_usb2phy_driver = {
	.probe		= vendor_usb2phy_probe,
	.remove		= vendor_usb2phy_remove,
	.driver		= {
		.name	= "vendor-usb2phy",
		.of_match_table = vendor_usb2phy_dt_match,
	},
};
module_platform_driver(vendor_usb2phy_driver);

MODULE_AUTHOR("BSP");
MODULE_DESCRIPTION("Vendor USB2.0 PHY driver");
MODULE_LICENSE("GPL v2");
