/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2023. All rights reserved.
 */

#include "linux/delay.h"
#include "pcie_bsp_init.h"
#include "pcie_bsp_rc.h"
#include "pcie_bsp_plat.h"
#include "../../drivers/phy/vendor/phy_vendor_h10cc.h"
#include <linux/securec.h>
#include <linux/interrupt.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/mfd/syscon.h>
#include <linux/of_address.h>
#include <linux/of_pci.h>
#include <linux/platform_device.h>
#include <linux/of_device.h>
#include <linux/pci-acpi.h>
#include <linux/pci-ecam.h>
#include <linux/regmap.h>
#include <linux/irqdomain.h>
#include <linux/msi.h>
#include <linux/irqchip/chained_irq.h>
#include <linux/gpio.h>
#include <linux/wait.h>

#define WING_PCIE_BUS_SHIFT 20
#define WING_PCIE_DEV_SHIFT 12

#ifdef CONFIG_WING_PCIE_AER_IRQ
int g_aer_irq;
#endif

static int wing_pcie_get_iomem(struct platform_device *pdev, struct wing_pcie *wp)
{
	struct device *dev = &pdev->dev;
	const char *type;

	/* Check for device type */
	type = of_get_property(dev->of_node, "device_type", NULL);
	if (!type || strcmp(type, "pci")) {
		dev_err(dev, "invalid \"device_type\" %s\n", type);
		return -EINVAL;
	}

	wp->controller = wing_pcie_map_resource(pdev, "controller");
	if (IS_ERR_OR_NULL(wp->controller))
		return -1;

	wp->config = wing_pcie_map_resource(pdev, "config");
	if (IS_ERR_OR_NULL(wp->config))
		goto free_peri_crg;

	wp->otpc_base = wing_pcie_map_resource(pdev, "otpc_base");
	if (IS_ERR_OR_NULL(wp->otpc_base))
		goto free_peri_crg;

	return 0;

free_peri_crg:
	iounmap(wp->controller);
	wp->controller = NULL;

	return -1;
}

static void wing_pcie_get_parse_from_dts(struct platform_device *pdev, struct wing_pcie *wp)
{
	struct device *dev = &pdev->dev;

	/* Get eri IRQ number */
	wp->irq_eri = platform_get_irq_byname(pdev, "eri");
	if (wp->irq_eri < 0)
		dev_err(dev, "failed to get ERI IRQ %d\n", wp->irq_eri);

	if (IS_ENABLED(CONFIG_PCI_MSI)) {
		/* Get MSI IRQ number */
		wp->irq_msi = platform_get_irq_byname(pdev, "msi");
		if (wp->irq_msi < 0)
			dev_err(dev, "failed to get MSI IRQ %d\n", wp->irq_msi);
	}
}

static int wing_pcie_get_resources(struct platform_device *pdev, struct wing_pcie *wp)
{
	int ret;
	struct device *dev = &pdev->dev;

	wing_pcie_get_driver_name(wp, dev);

	ret = wing_pcie_get_iomem(pdev, wp);
	if (ret != 0)
		return ret;

	wing_pcie_get_parse_from_dts(pdev, wp);

	platform_set_drvdata(pdev, wp);

	return 0;
}

#define PCI_MODE_LEN 20
static char g_early_pci_mode[PCI_MODE_LEN];

static int __init cmdline_parse_pci_mode(char *p)
{
	if (strncpy_s(g_early_pci_mode, sizeof(g_early_pci_mode), p, sizeof(g_early_pci_mode) - 1) != EOK) {
		printk("parase pcie_mode error!!!\n");
		return -1;
	}
	return 0;
}
__setup("pcie_mode=", cmdline_parse_pci_mode);

static enum hiwing_pciec_mode get_pcie_mode(struct platform_device *pdev)
{
	bool ep_mode = of_property_read_bool(pdev->dev.of_node, "pcie-ep");
	bool rc_mode = of_property_read_bool(pdev->dev.of_node, "pcie-rc");

	if (!strcmp(g_early_pci_mode, "rc")) {
		return PCIE_RC;
	}

	if (!strcmp(g_early_pci_mode, "ep")) {
		return PCIE_EP;
	}

	if (!ep_mode && !rc_mode) {
		dev_printk(KERN_INFO, &pdev->dev, "the pciec mode not configured, set pciec mode to pcie-ep.\n");
		return PCIE_EP;
	}

	if (ep_mode && rc_mode) {
		dev_printk(KERN_INFO, &pdev->dev, "invalid pciec mode, set pciec mode to pcie-ep.\n");
		return PCIE_EP;
	}

	if (ep_mode) {
		return PCIE_EP;
	}

	if (rc_mode) {
		return PCIE_RC;
	}

	dev_printk(KERN_INFO, &pdev->dev, "error pciec mode, set pciec mode to pcie-ep.\n");
	return PCIE_EP;
}

static enum link_speed get_pcie_speed(struct platform_device *pdev)
{
	u32 pcie_speed;
	if (of_property_read_u32(pdev->dev.of_node, "pcie-speed", &pcie_speed)) {
		dev_info(&pdev->dev, "not define pcie speed, default pcie speed is gen3\n");
		return PCIE_GEN3;
	}

	switch (pcie_speed) {
	case 0x1:
		return PCIE_GEN1;
	case 0x2:
		return PCIE_GEN2;
	default:
		dev_info(&pdev->dev, "invalid pcie speed, default pcie speed is gen3\n");
	}

	return PCIE_GEN3;
}

#define DEFAULT_PCIE_PRESET 0x4

static u32 get_pcie_preset(struct platform_device *pdev)
{
	u32 pcie_preset;
	if (of_property_read_u32(pdev->dev.of_node, "pcie-preset", &pcie_preset) || pcie_preset > 10) {
		dev_info(&pdev->dev, "invalid pcie preset, default pcie preset is 0x4\n");
		return DEFAULT_PCIE_PRESET;
	}

	return DEFAULT_PCIE_PRESET;
}

static int wing_pcie_pltm_probe(struct platform_device *pdev)
{
	int ret;
	struct device *dev;
	struct wing_pcie *wp;
	enum hiwing_pciec_mode pciec_mode;

	if (pdev == NULL)
		return -ENODEV;

	dev = &pdev->dev;

	if (dev == NULL)
		return -ENODEV;

	pciec_mode = get_pcie_mode(pdev);

	if (pciec_mode == PCIE_RC) {
		struct pci_host_bridge *bridge;

		bridge = devm_pci_alloc_host_bridge(dev, sizeof(*wp));
		if (bridge == NULL)
			return -ENODEV;

		wp = pci_host_bridge_priv(bridge);
		wp->speed = get_pcie_speed(pdev);
		wp->pcie_preset = get_pcie_preset(pdev);
		wp->dev = dev;
		wp->pciec_mode = pciec_mode;

		ret = wing_pcie_get_resources(pdev, wp);
		if (ret != 0)
			return -1;

		ret = wing_pcie_rc_port_init(wp, bridge);
		mdelay(1);
		if (ret)
			goto error_out;
	} else {
		wp = devm_kzalloc(dev, sizeof(*wp), GFP_KERNEL);

		wp->dev = dev;
		wp->speed = get_pcie_speed(pdev);
		wp->pcie_preset = get_pcie_preset(pdev);
		wp->pciec_mode = pciec_mode;

		ret = wing_pcie_get_resources(pdev, wp);
		if (ret != 0)
			return -1;

		ret = wing_pcie_port_init(wp);
		mdelay(1);
		if (ret)
			goto error_out;
	}

	return 0;

error_out:

	return ret;
}

static void wing_pcie_iounmap_resource(struct wing_pcie *wp)
{
	if (wp->controller != NULL) {
		iounmap(wp->controller);
		wp->controller = NULL;
	}

	if (wp->config != NULL) {
		iounmap(wp->config);
		wp->config = NULL;
	}
}

static int __exit wing_pcie_pltm_remove(struct platform_device *pdev)
{
	struct wing_pcie *wp = platform_get_drvdata(pdev);
	int ret;

	if (wp == NULL) {
		pr_err("wp is NULL\n");
		return -1;
	}

	ret = wing_pcie_clk_phy_deinit(wp);
	if (ret != 0) {
		pr_err("deinit clk and phy failed\n");
		return ret;
	}

	wing_pcie_iounmap_resource(wp);

	return 0;
}

static struct of_device_id g_wing_pcie_of_match[] = {
	{
		.compatible = "vendor,pcie",
	},
	{},
};

static struct platform_driver g_wing_pcie_pltm_driver = {
	.remove     = __exit_p(wing_pcie_pltm_remove),
	.probe = wing_pcie_pltm_probe,
	.driver = {
		   .name = "vendor,pcie",
		   .owner  = THIS_MODULE,
		   .of_match_table = of_match_ptr(g_wing_pcie_of_match),
	},
};
module_platform_driver(g_wing_pcie_pltm_driver);

MODULE_AUTHOR("Wing");
MODULE_DESCRIPTION("Wing PCIe host controller driver");
MODULE_LICENSE("GPL v2");
