/*
 *
 * Copyright (c) 2012-2021 Hisilicon Technologies Co., Ltd.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 */

#include <linux/clk.h>
#include <linux/iopoll.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of_address.h>
#include <linux/of_mdio.h>
#include <linux/platform_device.h>
#include <linux/reset.h>
#include <linux/securec.h>
#include "mdio_gemac.h"

static int gemac_mdio_wait_ready(struct gemac_mdio_data *data)
{
	u32 val;
#define DELAY_US 20
#define TIMEOUT_US 10000
	return readl_poll_timeout(data->membase + MDIO_SINGLE_CMD,
				  val, !(val & MDIO_START), DELAY_US, TIMEOUT_US);
}

static int gemac_mdio_read(struct mii_bus *bus, int mii_id, int regnum)
{
	struct gemac_mdio_data *data = bus->priv;
	int ret;

	ret = gemac_mdio_wait_ready(data);
	if (ret)
		return ret;

	writel(MDIO_START_READ | ((u32)mii_id << BIT_PHY_ADDR_OFFSET) |
	       ((u32)regnum),
	       data->membase + MDIO_SINGLE_CMD);

	ret = gemac_mdio_wait_ready(data);
	if (ret)
		return ret;

	/* if read data is invalid, we just return 0 instead of -EAGAIN.
	 * This can make MDIO more robust when reading PHY status.
	 */
	if (readl(data->membase + MDIO_RDATA_STATUS))
		return 0;

	return readl(data->membase + MDIO_SINGLE_DATA) >> 16; /* 16:right shift */
}

static int gemac_mdio_write(struct mii_bus *bus, int mii_id, int regnum,
				 u16 value)
{
	struct gemac_mdio_data *data = bus->priv;
	int ret;

	ret = gemac_mdio_wait_ready(data);
	if (ret)
		return ret;

	writel(value, data->membase + MDIO_SINGLE_DATA);
	writel(MDIO_START_WRITE | ((u32)mii_id << BIT_PHY_ADDR_OFFSET) |
	       ((u32)regnum),
	       data->membase + MDIO_SINGLE_CMD);

	return gemac_mdio_wait_ready(data);
}

static void gemac_external_phy_reset(struct gemac_mdio_data const *data)
{
	if (data->phy_rst) {
		/* write 0 to cancel reset */
		reset_control_deassert(data->phy_rst);
		msleep(50); /* 50:delay */

		/* XX use CRG register to reset phy */
		/* RST_BIT, write 0 to reset phy, write 1 to cancel reset */
		reset_control_assert(data->phy_rst);

		/* delay some time to ensure reset ok,
		 * this depends on PHY hardware feature
		 */
		msleep(20); /* 20:delay */

		/* write 0 to cancel reset */
		reset_control_deassert(data->phy_rst);
		/* delay some time to ensure later MDIO access */
		msleep(80); /* 80:delay */
	}
}

static void gmac_mdiobus_init(struct mii_bus *bus, struct platform_device *const pdev)
{
	bus->name = "gemac_mii_bus";
	bus->read = &gemac_mdio_read;
	bus->write = &gemac_mdio_write;
	if (snprintf_s(bus->id, MII_BUS_ID_SIZE, MII_BUS_ID_SIZE, "%s", pdev->name) < 0)
		printk("snprintf_s failed!func:%s, line: %d\n", __func__, __LINE__);
	bus->parent = &pdev->dev;
	return;
}

static int gmac_mdio_of_get_param(struct platform_device *pdev, struct mii_bus *bus)
{
	struct gemac_mdio_data *data = bus->priv;
	struct resource *res = NULL;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (res == NULL || data == NULL)
		return -ENXIO;

	data->membase = devm_ioremap(&pdev->dev, res->start, resource_size(res));
	if (!data->membase)
		return -ENOMEM;

	data->clk_src = devm_clk_get(&pdev->dev, GSF_CLK_SRC_NAME);
	if (IS_ERR(data->clk_src))
		data->clk_src = NULL;

	data->clk = devm_clk_get(&pdev->dev, GSF_CLK_NAME);
	if (IS_ERR(data->clk)) {
		data->clk = devm_clk_get(&pdev->dev, NULL);
		if (IS_ERR(data->clk))
			return PTR_ERR(data->clk);
	}

	data->phy_rst = devm_reset_control_get(&pdev->dev, "phy_reset");
	if (IS_ERR(data->phy_rst))
		data->phy_rst = NULL;

	return 0;
}

static int gmac_mdio_enable_clk(struct mii_bus *bus)
{
	struct gemac_mdio_data *data = bus->priv;
	int ret = 0;

	if (data->clk_src != NULL) {
		ret = clk_prepare_enable(data->clk_src);
			if (ret != 0)
				return ret;
	}

	ret = clk_prepare_enable(data->clk);
	if (ret != 0) {
		if (data->clk_src != NULL)
			clk_disable_unprepare(data->clk_src);
	}

	return ret;
}

static int gmac_mdio_probe(struct platform_device *pdev)
{
	struct device_node *np = pdev->dev.of_node;
	struct mii_bus *bus = NULL;
	struct gemac_mdio_data *data = NULL;

	int ret = gemac_pinctrl_config(pdev);
	if (ret) {
		pr_err("gmac pinctrl config error=%d.\n", ret);
		return ret;
	}

	bus = mdiobus_alloc_size(sizeof(*data));
	if (bus == NULL)
		return -ENOMEM;

	gmac_mdiobus_init(bus, pdev);
	ret = gmac_mdio_of_get_param(pdev, bus);
	if (ret != 0)
		goto err_out_free_mdiobus;

	ret = gmac_mdio_enable_clk(bus);
	if (ret != 0)
		goto err_out_free_mdiobus;

	data = bus->priv;
	gemac_external_phy_reset(data);

	ret = of_mdiobus_register(bus, np);
	if (ret != 0)
		goto err_out_disable_clk;

	platform_set_drvdata(pdev, bus);

	return 0;

err_out_disable_clk:
	clk_disable_unprepare(data->clk);
	if (data->clk_src != NULL)
		clk_disable_unprepare(data->clk_src);
err_out_free_mdiobus:
	mdiobus_free(bus);
	return ret;
}

static int gemac_mdio_remove(struct platform_device *pdev)
{
	struct mii_bus *bus = platform_get_drvdata(pdev);
	struct gemac_mdio_data *data = bus->priv;

	mdiobus_unregister(bus);
	clk_disable_unprepare(data->clk);
	mdiobus_free(bus);

	return 0;
}

static const struct of_device_id gemac_mdio_dt_ids[] = {
	{ .compatible = "vendor,gemac-mdio" },
	{ }
};
MODULE_DEVICE_TABLE(of, gemac_mdio_dt_ids);

static struct platform_driver gemac_mdio_driver = {
	.probe = gmac_mdio_probe,
	.remove = gemac_mdio_remove,
	.driver = {
		.name = "vendor-gemac-mdio",
		.of_match_table = gemac_mdio_dt_ids,
	},
};

module_platform_driver(gemac_mdio_driver);

MODULE_DESCRIPTION("Vendor Gigabit Ethernet MAC MDIO interface driver");
MODULE_AUTHOR("Vendor>");
MODULE_LICENSE("GPL v2");
