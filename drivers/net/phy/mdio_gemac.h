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

#ifndef __MDIO_VENDOR_GEMAC_H__
#define  __MDIO_VENDOR_GEMAC_H__

#define GSF_CLK_SRC_NAME	"gsf_clk_src"
#define GSF_CLK_NAME		"gsf_clk"

#define MDIO_SINGLE_CMD		0x00
#define MDIO_SINGLE_DATA	0x04
#define MDIO_RDATA_STATUS	0x10
#define BIT_PHY_ADDR_OFFSET	8
#define MDIO_WRITE		BIT(16)
#define MDIO_READ		BIT(17)
#define MDIO_START		BIT(20)
#define MDIO_START_READ		(MDIO_START | MDIO_READ)
#define MDIO_START_WRITE	(MDIO_START | MDIO_WRITE)

struct gemac_mdio_data {
	struct clk *clk_src;
	struct clk *clk;
	struct reset_control *phy_rst;
	void __iomem *membase;
};

static inline int gemac_pinctrl_config(struct platform_device const *pdev)
{
	return 0;
}

#endif /* __MDIO_VENDOR_GEMAC_H__ */
