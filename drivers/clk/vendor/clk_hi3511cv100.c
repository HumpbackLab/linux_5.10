/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2023. All rights reserved.
 */

#include <dt-bindings/clock/hi3511cv100-clock.h>
#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include "clk.h"
#include "crg.h"
#include "reset.h"

static const struct bsp_fixed_rate_clock hi3511cv100_fixed_rate_clks[] = {
	{ HI3511CV100_FIXED_1200M, "1200m",    NULL, 0, 1200000000, },
	{ HI3511CV100_FIXED_400M, "400m",    NULL, 0, 400000000, },
	{ HI3511CV100_FIXED_300M, "300m",    NULL, 0, 300000000, },
	{ HI3511CV100_FIXED_267M, "267m",    NULL, 0, 267000000, },
	{ HI3511CV100_FIXED_219M, "219m",    NULL, 0, 219000000, },
	{ HI3511CV100_FIXED_200M, "200m",    NULL, 0, 200000000, },
	{ HI3511CV100_FIXED_198M, "198m",    NULL, 0, 198000000, },
	{ HI3511CV100_FIXED_150M, "150m",    NULL, 0, 150000000, },
	{ HI3511CV100_FIXED_120M, "120m",    NULL, 0, 120000000, },
	{ HI3511CV100_FIXED_100M, "100m",    NULL, 0, 100000000, },
	{ HI3511CV100_FIXED_61M, "61m",     NULL, 0, 61000000, },
	{ HI3511CV100_FIXED_50M, "50m",     NULL, 0, 50000000, },
	{ HI3511CV100_FIXED_25M, "25m",     NULL, 0, 25000000, },
	{ HI3511CV100_FIXED_24M, "24m",     NULL, 0, 24000000, },
	{ HI3511CV100_FIXED_12M, "12m",     NULL, 0, 12000000, },
	{ HI3511CV100_FIXED_6M, "6m",      NULL, 0, 6000000, },
	{ HI3511CV100_FIXED_3M, "3m",      NULL, 0, 3000000, },
	{ HI3511CV100_FIXED_1M, "1m",      NULL, 0, 1000000, },
	{ HI3511CV100_FIXED_400K, "400k",    NULL, 0, 400000, },
};

static const char *fmc_mux_p[] __initdata = {
	"24m", "100m", "150m", "200m", "219m", "267m", "300m", "400m"
};

static u32 fmc_mux_table[] = {0, 1, 2, 3, 4, 5, 6, 7};

static const char *uart_mux_p[] __initdata = {"100m", "50m", "24m", "3m"};

static u32 uart_mux_table[] = {0, 1, 2, 3};

static const char *spi_mux_p[] __initdata = {"100m", "200m"};

static u32 spi_mux_table[] = {0, 1};

static const char *i2c_mux_p[] __initdata = {
	"50m", "100m"
};
static u32 i2c_mux_table[] = {0, 1};

static const char *mmc_mux_p[] __initdata = {
	"400k", "25m", "50m", "100m", "120m", "150m"
};
static const char *eth_mux_p[] __initconst = {"61m", "100m"};
static u32 mmc_mux_table[] = {0, 1, 2, 3, 4, 5};
static u32 eth_mux_table[] = {0, 1};

static const char * pwm0_mux_p[] __initdata = {"1m", "24m", "198m"};
static u32 pwm0_mux_table[] = {0, 1, 2};

static struct bsp_mux_clock hi3511cv100_mux_clks[] __initdata = {
	{
		HI3511CV100_FMC_MUX, "fmc_mux", fmc_mux_p, ARRAY_SIZE(fmc_mux_p),
		CLK_SET_RATE_PARENT, 0x3f40, 12, 3, 0, fmc_mux_table,
	},
	{
		HI3511CV100_MMC0_MUX, "mmc0_mux", mmc_mux_p, ARRAY_SIZE(mmc_mux_p),
		CLK_SET_RATE_PARENT, 0x35c0, 24, 3, 0, mmc_mux_table,
	},
	{
		HI3511CV100_UART0_MUX, "uart_mux0", uart_mux_p, ARRAY_SIZE(uart_mux_p),
		CLK_SET_RATE_PARENT, 0x4180, 12, 2, 0, uart_mux_table,
	},
	{
		HI3511CV100_UART1_MUX, "uart_mux1", uart_mux_p, ARRAY_SIZE(uart_mux_p),
		CLK_SET_RATE_PARENT, 0x4188, 12, 2, 0, uart_mux_table,
	},
	{
		HI3511CV100_UART2_MUX, "uart_mux2", uart_mux_p, ARRAY_SIZE(uart_mux_p),
		CLK_SET_RATE_PARENT, 0x4190, 12, 2, 0, uart_mux_table,
	},
	{
		HI3511CV100_UART3_MUX, "uart_mux3", uart_mux_p, ARRAY_SIZE(uart_mux_p),
		CLK_SET_RATE_PARENT, 0x4198, 12, 2, 0, uart_mux_table,
	},
	{
		HI3511CV100_I2C0_MUX, "i2c_mux0", i2c_mux_p, ARRAY_SIZE(i2c_mux_p),
		CLK_SET_RATE_PARENT, 0x4280, 12, 1, 0, i2c_mux_table,
	},
	{
		HI3511CV100_I2C1_MUX, "i2c_mux1", i2c_mux_p, ARRAY_SIZE(i2c_mux_p),
		CLK_SET_RATE_PARENT, 0x4288, 12, 1, 0, i2c_mux_table,
	},
	{
		HI3511CV100_I2C2_MUX, "i2c_mux2", i2c_mux_p, ARRAY_SIZE(i2c_mux_p),
		CLK_SET_RATE_PARENT, 0x4290, 12, 1, 0, i2c_mux_table,
	},
	{
		HI3511CV100_I2C3_MUX, "i2c_mux3", i2c_mux_p, ARRAY_SIZE(i2c_mux_p),
		CLK_SET_RATE_PARENT, 0x4298, 12, 1, 0, i2c_mux_table,
	},
	{
		HI3511CV100_SPI0_MUX, "spi_mux0", spi_mux_p, ARRAY_SIZE(spi_mux_p),
		CLK_SET_RATE_PARENT, 0x4480, 8, 1, 0, spi_mux_table,
	},
	{
		HI3511CV100_SPI1_MUX, "spi_mux1", spi_mux_p, ARRAY_SIZE(spi_mux_p),
		CLK_SET_RATE_PARENT, 0x4488, 8, 1, 0, spi_mux_table,
	},
	{
		HI3511CV100_ETH_MUX, "eth_mux", eth_mux_p, ARRAY_SIZE(eth_mux_p),
		CLK_SET_RATE_PARENT, 0x37cc, 7, 1, 0, eth_mux_table,
	},
	{
		HI3511CV100_PWM0_MUX, "pwm0_mux",
		pwm0_mux_p, ARRAY_SIZE(pwm0_mux_p),
		CLK_SET_RATE_PARENT, 0x4598, 12, 2, 0, pwm0_mux_table
	},
};

static struct bsp_fixed_factor_clock hi3511cv100_fixed_factor_clks[] __initdata
	= { };

static struct bsp_gate_clock hi3511cv100_gate_clks[] __initdata = {
	{
		HI3511CV100_FMC_CLK, "clk_fmc", "fmc_mux",
		CLK_SET_RATE_PARENT, 0x3F40, 4, 0,
	},
	{
		HI3511CV100_MMC0_CLK, "clk_mmc0", "mmc0_mux",
		CLK_SET_RATE_PARENT, 0x35c0, 0, 0,
	},
	{
		HI3511CV100_MMC0_HCLK, "hclk_mmc0", "mmc0_mux",
		CLK_SET_RATE_PARENT, 0x35c0, 1, 0,
	},
	{
		HI3511CV100_UART0_CLK, "clk_uart0", "uart_mux0",
		CLK_SET_RATE_PARENT, 0x4180, 4, 0,
	},
	{
		HI3511CV100_UART1_CLK, "clk_uart1", "uart_mux1",
		CLK_SET_RATE_PARENT, 0x4188, 4, 0,
	},
	{
		HI3511CV100_UART2_CLK, "clk_uart2", "uart_mux2",
		CLK_SET_RATE_PARENT, 0x4190, 4, 0,
	},
	{
		HI3511CV100_UART3_CLK, "clk_uart3", "uart_mux3",
		CLK_SET_RATE_PARENT, 0x4198, 4, 0,
	},
	{
		HI3511CV100_SPI0_CLK, "clk_spi0", "spi_mux0",
		CLK_SET_RATE_PARENT, 0x4480, 4, 0,
	},
	{
		HI3511CV100_SPI1_CLK, "clk_spi1", "spi_mux1",
		CLK_SET_RATE_PARENT, 0x4488, 4, 0,
	},
	{
		HI3511CV100_I2C0_CLK, "clk_i2c0", "i2c_mux0",
		CLK_SET_RATE_PARENT, 0x4280, 4, 0,
	},
	{
		HI3511CV100_I2C1_CLK, "clk_i2c1", "i2c_mux1",
		CLK_SET_RATE_PARENT, 0x4288, 4, 0,
	},
	{
		HI3511CV100_I2C2_CLK, "clk_i2c2", "i2c_mux2",
		CLK_SET_RATE_PARENT, 0x4290, 4, 0,
	},
	{
		HI3511CV100_I2C3_CLK, "clk_i2c3", "i2c_mux3",
		CLK_SET_RATE_PARENT, 0x4298, 4, 0,
	},
	{
		HI3511CV100_ETH0_CLK, "clk_eth0", "eth_mux",
		CLK_SET_RATE_PARENT, 0x37c4, 4, 0,
	},
	{
		HI3511CV100_ETH0_MACIF_CLK, "clk_eth0_macif", "eth_mux",
		CLK_SET_RATE_PARENT, 0x37c0, 4, 0,
	},
	{
		HI3511CV100_ETH0_MACIF_SRC_CLK_500M, "clk_eth0_macif_src_500m", "eth_mux",
		CLK_SET_RATE_PARENT, 0x37c0, 8, 0,
	},
	{
		HI3511CV100_ETH0_MACIF_SRC_CLK_50M, "clk_eth0_macif_src_50m", "eth_mux",
		CLK_SET_RATE_PARENT, 0x37c0, 9, 0,
	},
	{
		HI3511CV100_ETH1_CLK, "clk_eth1", "eth_mux",
		CLK_SET_RATE_PARENT, 0x3804, 4, 0,
	},
	{
		HI3511CV100_ETH1_MACIF_CLK, "clk_eth1_macif", "eth_mux",
		CLK_SET_RATE_PARENT, 0x3800, 4, 0,
	},
	{
		HI3511CV100_ETH1_MACIF_SRC_CLK_500M, "clk_eth1_macif_src_500m", "eth_mux",
		CLK_SET_RATE_PARENT, 0x3800, 8, 0,
	},
	{
		HI3511CV100_ETH1_MACIF_SRC_CLK_50M, "clk_eth1_macif_src_50m", "eth_mux",
		CLK_SET_RATE_PARENT, 0x3800, 9, 0,
	},
	{
		HI3511CV100_EDMAC_AXICLK, "clk_edmac_axi", NULL,
		CLK_SET_RATE_PARENT, 0x2a80, 5, 0,
	},
	{
		HI3511CV100_EDMAC_APBCLK, "clk_edmac_apb", NULL,
		CLK_SET_RATE_PARENT, 0x2a80, 4, 0,
	},
	{
		HI3511CV100_GPIO0_CLK, "clk_gpio0", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 0, 0,
	},
	{
		HI3511CV100_GPIO1_CLK, "clk_gpio1", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 1, 0,
	},
	{
		HI3511CV100_GPIO2_CLK, "clk_gpio2", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 2, 0,
	},
	{
		HI3511CV100_GPIO3_CLK, "clk_gpio3", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 3, 0,
	},
	{
		HI3511CV100_GPIO4_CLK, "clk_gpio4", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 4, 0,
	},
	{
		HI3511CV100_GPIO5_CLK, "clk_gpio5", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 5, 0,
	},
	{
		HI3511CV100_GPIO6_CLK, "clk_gpio6", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 6, 0,
	},
	{
		HI3511CV100_GPIO7_CLK, "clk_gpio7", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 7, 0,
	},
	{
		HI3511CV100_GPIO8_CLK, "clk_gpio8", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 8, 0,
	},
	{
		HI3511CV100_GPIO9_CLK, "clk_gpio9", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 9, 0,
	},
	{
		HI3511CV100_GPIO10_CLK, "clk_gpio10", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 10, 0,
	},
	/* lsadc */
	{
		HI3511CV100_LSADC_CLK, "clk_lsadc", NULL,
		CLK_SET_RATE_PARENT, 0x46c0, 4, 0,
	},
	/* pwm0 */
	{
		HI3511CV100_PWM0_CLK, "clk_pwm0", "pwm0_mux",
		CLK_SET_RATE_PARENT, 0x4598, 4, 0,
	},
	/* usb ctrl0 */
	{
		HI3511CV100_USB_CTRL0_UTMI_CLK, "clk_usb_ctrl0_utmi", NULL,
		CLK_SET_RATE_PARENT, 0x3940, 10, 0,
	},
	{
		HI3511CV100_USB_CTRL0_BUS_CLK, "clk_usb_ctrl0_bus", NULL,
		CLK_SET_RATE_PARENT, 0x3940, 8, 0,
	},
	{
		HI3511CV100_USB_CTRL0_SYS_CLK, "clk_usb_ctrl0_sys", NULL,
		CLK_SET_RATE_PARENT, 0x3940, 6, 0,
	},
	{
		HI3511CV100_USB_CTRL0_REF_CLK, "clk_usb_ctrl0_ref", NULL,
		CLK_SET_RATE_PARENT, 0x3940, 5, 0,
	},
	{
		HI3511CV100_USB_CTRL0_SUSPEND_CLK, "clk_usb_ctrl0_suspend", NULL,
		CLK_SET_RATE_PARENT, 0x3940, 4, 0,
	},
	{
		HI3511CV100_USB_CTRL0_PCS_MCLKA_CLK, "clk_usb_ctrl0_pcs_mclka", NULL,
		CLK_SET_RATE_PARENT, 0x3940, 14, 0,
	},
	{
		HI3511CV100_USB_CTRL0_PCS_MCLKB_CLK, "clk_usb_ctrl0_pcs_mclkb", NULL,
		CLK_SET_RATE_PARENT, 0x3940, 13, 0,
	},
	{
		HI3511CV100_USB_CTRL0_PCS_RX0_CLK, "clk_usb_ctrl0_pcs_rx0", NULL,
		CLK_SET_RATE_PARENT, 0x3940, 12, 0,
	},
	{
		HI3511CV100_USB_CTRL0_PCS_APB_CLK, "clk_usb_ctrl0_pcs_apb", NULL,
		CLK_SET_RATE_PARENT, 0x3940, 11, 0,
	},
	/* usb ctrl1 */
	{
		HI3511CV100_USB_CTRL1_UTMI_CLK, "clk_usb_ctrl1_utmi", NULL,
		CLK_SET_RATE_PARENT, 0x3948, 10, 0,
	},
	{
		HI3511CV100_USB_CTRL1_BUS_CLK, "clk_usb_ctrl1_bus", NULL,
		CLK_SET_RATE_PARENT, 0x3948, 8, 0,
	},
	{
		HI3511CV100_USB_CTRL1_SYS_CLK, "clk_usb_ctrl1_sys", NULL,
		CLK_SET_RATE_PARENT, 0x3948, 6, 0,
	},
	{
		HI3511CV100_USB_CTRL1_REF_CLK, "clk_usb_ctrl1_ref", NULL,
		CLK_SET_RATE_PARENT, 0x3948, 5, 0,
	},
	{
		HI3511CV100_USB_CTRL1_SUSPEND_CLK, "clk_usb_ctrl1_suspend", NULL,
		CLK_SET_RATE_PARENT, 0x3948, 4, 0,
	},
	{
		HI3511CV100_USB_CTRL1_PCS_MCLKA_CLK, "clk_usb_ctrl1_pcs_mclka", NULL,
		CLK_SET_RATE_PARENT, 0x3948, 14, 0,
	},
	{
		HI3511CV100_USB_CTRL1_PCS_MCLKB_CLK, "clk_usb_ctrl1_pcs_mclkb", NULL,
		CLK_SET_RATE_PARENT, 0x3948, 13, 0,
	},
	{
		HI3511CV100_USB_CTRL1_PCS_RX0_CLK, "clk_usb_ctrl1_pcs_rx0", NULL,
		CLK_SET_RATE_PARENT, 0x3948, 12, 0,
	},
	{
		HI3511CV100_USB_CTRL1_PCS_APB_CLK, "clk_usb_ctrl1_pcs_apb", NULL,
		CLK_SET_RATE_PARENT, 0x3948, 11, 0,
	},
	/* usb2.0 phy0 */
	{
		HI3511CV100_USB2_PHY0_PLL_CLK, "clk_usb2_phy0_pll", NULL,
		CLK_SET_RATE_PARENT, 0x38c0, 5, 0,
	},
	{
		HI3511CV100_USB2_PHY0_XTAL_CLK, "clk_usb2_phy0_xtal", NULL,
		CLK_SET_RATE_PARENT, 0x38c0, 4, 0,
	},
	/* usb2.0 phy1 */
	{
		HI3511CV100_USB2_PHY1_PLL_CLK, "clk_usb2_phy1_pll", NULL,
		CLK_SET_RATE_PARENT, 0x38c4, 5, 0,
	},
	{
		HI3511CV100_USB2_PHY1_XTAL_CLK, "clk_usb2_phy1_xtal", NULL,
		CLK_SET_RATE_PARENT, 0x38c4, 4, 0,
	},
};

static __init struct bsp_clock_data *hi3511cv100_clk_register(
		struct platform_device *pdev)
{
	struct bsp_clock_data *clk_data = NULL;
	int ret;

	clk_data = bsp_clk_alloc(pdev, HI3511CV100_NR_CLKS);
	if (clk_data == NULL)
		return  ERR_PTR(-ENOMEM);

	ret = bsp_clk_register_fixed_rate(hi3511cv100_fixed_rate_clks,
			ARRAY_SIZE(hi3511cv100_fixed_rate_clks), clk_data);
	if (ret)
		return ERR_PTR(ret);

	ret = bsp_clk_register_mux(hi3511cv100_mux_clks,
			ARRAY_SIZE(hi3511cv100_mux_clks), clk_data);
	if (ret)
		goto unregister_fixed_rate;

	ret = bsp_clk_register_fixed_factor(hi3511cv100_fixed_factor_clks,
			ARRAY_SIZE(hi3511cv100_fixed_factor_clks), clk_data);
	if (ret)
		goto unregister_mux;

	ret = bsp_clk_register_gate(hi3511cv100_gate_clks,
			ARRAY_SIZE(hi3511cv100_gate_clks), clk_data);
	if (ret)
		goto unregister_factor;

	ret = of_clk_add_provider(pdev->dev.of_node,
			of_clk_src_onecell_get, &clk_data->clk_data);
	if (ret)
		goto unregister_gate;

	return clk_data;

unregister_gate:
	bsp_clk_unregister_gate(hi3511cv100_gate_clks,
			ARRAY_SIZE(hi3511cv100_gate_clks), clk_data);
unregister_factor:
	bsp_clk_unregister_fixed_factor(hi3511cv100_fixed_factor_clks,
			ARRAY_SIZE(hi3511cv100_fixed_factor_clks), clk_data);
unregister_mux:
	bsp_clk_unregister_mux(hi3511cv100_mux_clks,
			ARRAY_SIZE(hi3511cv100_mux_clks),
			clk_data);
unregister_fixed_rate:
	bsp_clk_unregister_fixed_rate(hi3511cv100_fixed_rate_clks,
			ARRAY_SIZE(hi3511cv100_fixed_rate_clks), clk_data);
	return ERR_PTR(ret);
}

static __init void hi3511cv100_clk_unregister(const struct platform_device *pdev)
{
	struct bsp_crg_dev *crg = platform_get_drvdata(pdev);

	of_clk_del_provider(pdev->dev.of_node);

	bsp_clk_unregister_gate(hi3511cv100_gate_clks,
			ARRAY_SIZE(hi3511cv100_gate_clks), crg->clk_data);

	bsp_clk_unregister_mux(hi3511cv100_mux_clks,
			ARRAY_SIZE(hi3511cv100_mux_clks), crg->clk_data);

	bsp_clk_unregister_fixed_factor(hi3511cv100_fixed_factor_clks,
			ARRAY_SIZE(hi3511cv100_fixed_factor_clks), crg->clk_data);

	bsp_clk_unregister_fixed_rate(hi3511cv100_fixed_rate_clks,
			ARRAY_SIZE(hi3511cv100_fixed_rate_clks), crg->clk_data);
}

static const struct bsp_crg_funcs hi3511cv100_crg_funcs = {
	.register_clks = hi3511cv100_clk_register,
	.unregister_clks = hi3511cv100_clk_unregister,
};

static const struct of_device_id hi3511cv100_crg_match_table[] = {
	{
		.compatible = "vendor,hi3511cv100_clock",
		.data = &hi3511cv100_crg_funcs
	},
	{ }
};
MODULE_DEVICE_TABLE(of, hi3511cv100_crg_match_table);

static int hi3511cv100_crg_probe(struct platform_device *pdev)
{
	struct bsp_crg_dev *crg = NULL;

	crg = devm_kmalloc(&pdev->dev, sizeof(*crg), GFP_KERNEL);
	if (crg == NULL)
		return -ENOMEM;

	crg->funcs = of_device_get_match_data(&pdev->dev);
	if (crg->funcs == NULL)
		return -ENOENT;

	crg->rstc = vendor_reset_init(pdev);
	if (crg->rstc == NULL)
		return -ENOMEM;

	crg->clk_data = crg->funcs->register_clks(pdev);
	if (IS_ERR(crg->clk_data)) {
		bsp_reset_exit(crg->rstc);
		return PTR_ERR(crg->clk_data);
	}

	platform_set_drvdata(pdev, crg);
	return 0;
}

static int hi3511cv100_crg_remove(struct platform_device *pdev)
{
	struct bsp_crg_dev *crg = platform_get_drvdata(pdev);

	bsp_reset_exit(crg->rstc);
	crg->funcs->unregister_clks(pdev);
	return 0;
}

static struct platform_driver hi3511cv100_crg_driver = {
	.probe          = hi3511cv100_crg_probe,
	.remove     = hi3511cv100_crg_remove,
	.driver         = {
		.name   = "hi3511cv100_clock",
		.of_match_table = hi3511cv100_crg_match_table,
	},
};

static int __init hi3511cv100_crg_init(void)
{
	return platform_driver_register(&hi3511cv100_crg_driver);
}
core_initcall(hi3511cv100_crg_init);

static void __exit hi3511cv100_crg_exit(void)
{
	platform_driver_unregister(&hi3511cv100_crg_driver);
}
module_exit(hi3511cv100_crg_exit);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("HiSilicon Hi3511CV100 CRG Driver");
