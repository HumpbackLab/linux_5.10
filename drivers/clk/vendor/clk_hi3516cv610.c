/*
 * HI3516CV610 Clock Driver
 *
 * Copyright (c) 2016-2017 HiSilicon Technologies Co., Ltd.
 *
 * This program is free software; you can redistribute  it and/or modify it
 * under  the terms of  the GNU General Public License as published by the
 * Free Software Foundation;  either version 2 of the  License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include <dt-bindings/clock/hi3516cv610-clock.h>
#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include "clk.h"
#include "crg.h"
#include "reset.h"

static const struct bsp_fixed_rate_clock hi3516cv610_fixed_rate_clks[] = {
	{ HI3516CV610_FIXED_2400M, "2400m",   NULL, 0, 2400000000u, },
	{ HI3516CV610_FIXED_1200M, "1200m",   NULL, 0, 1200000000, },
	{ HI3516CV610_FIXED_1188M, "1188m",   NULL, 0, 1188000000, },
	{ HI3516CV610_FIXED_896M, "896m",    NULL, 0, 896000000, },
	{ HI3516CV610_FIXED_800M, "800m",    NULL, 0, 800000000, },
	{ HI3516CV610_FIXED_792M, "792m",    NULL, 0, 792000000, },
	{ HI3516CV610_FIXED_786M, "786m",    NULL, 0, 786000000, },
	{ HI3516CV610_FIXED_750M, "750m",    NULL, 0, 750000000, },
	{ HI3516CV610_FIXED_700M, "700m",    NULL, 0, 700000000, },
	{ HI3516CV610_FIXED_672M, "672m",    NULL, 0, 672000000, },
	{ HI3516CV610_FIXED_600M, "600m",    NULL, 0, 600000000, },
	{ HI3516CV610_FIXED_594M, "594m",    NULL, 0, 594000000, },
	{ HI3516CV610_FIXED_560M, "560m",    NULL, 0, 560000000, },
	{ HI3516CV610_FIXED_500M, "500m",    NULL, 0, 500000000, },
	{ HI3516CV610_FIXED_475M, "475m",    NULL, 0, 475000000, },
	{ HI3516CV610_FIXED_396M, "396m",    NULL, 0, 396000000, },
	{ HI3516CV610_FIXED_300M, "300m",    NULL, 0, 300000000, },
	{ HI3516CV610_FIXED_297M, "297m",    NULL, 0, 297000000, },
	{ HI3516CV610_FIXED_264M, "264m",    NULL, 0, 264000000, },
	{ HI3516CV610_FIXED_257M, "257m",    NULL, 0, 257000000, },
	{ HI3516CV610_FIXED_250M, "250m",    NULL, 0, 250000000, },
	{ HI3516CV610_FIXED_237P_5M, "237p5m",  NULL, 0, 237500000, },
	{ HI3516CV610_FIXED_200M, "200m",    NULL, 0, 200000000, },
	{ HI3516CV610_FIXED_198M, "198m",    NULL, 0, 198000000, },
	{ HI3516CV610_FIXED_187P_5M, "187p5m",   NULL, 0, 187500000, },
	{ HI3516CV610_FIXED_150M, "150m",    NULL, 0, 150000000, },
	{ HI3516CV610_FIXED_148P_5M, "148p5m",  NULL, 0, 148500000, },
	{ HI3516CV610_FIXED_134M, "134m",    NULL, 0, 134000000, },
	{ HI3516CV610_FIXED_108M, "108m",    NULL, 0, 108000000, },
	{ HI3516CV610_FIXED_100M, "100m",    NULL, 0, 100000000, },
	{ HI3516CV610_FIXED_99M, "99m",     NULL, 0, 99000000, },
	{ HI3516CV610_FIXED_74P_25M, "74p25m",  NULL, 0, 74250000, },
	{ HI3516CV610_FIXED_72M, "72m",     NULL, 0, 72000000, },
	{ HI3516CV610_FIXED_64M, "64m",     NULL, 0, 64000000, },
	{ HI3516CV610_FIXED_60M, "61m",     NULL, 0, 61000000, },
	{ HI3516CV610_FIXED_60M, "60m",     NULL, 0, 60000000, },
	{ HI3516CV610_FIXED_54M, "54m",     NULL, 0, 54000000, },
	{ HI3516CV610_FIXED_50M, "50m",     NULL, 0, 50000000, },
	{ HI3516CV610_FIXED_49P_5M, "49p5m",   NULL, 0, 49500000, },
	{ HI3516CV610_FIXED_37P_125M, "37p125m", NULL, 0, 37125000, },
	{ HI3516CV610_FIXED_36M, "36m",     NULL, 0, 36000000, },
	{ HI3516CV610_FIXED_27M, "27m",     NULL, 0, 27000000, },
	{ HI3516CV610_FIXED_25M, "25m",     NULL, 0, 25000000, },
	{ HI3516CV610_FIXED_24M, "24m",     NULL, 0, 24000000, },
	{ HI3516CV610_FIXED_12M, "12m",     NULL, 0, 12000000, },
	{ HI3516CV610_FIXED_12P_288M, "12p288m", NULL, 0, 12288000, },
	{ HI3516CV610_FIXED_6M, "6m",      NULL, 0, 6000000, },
	{ HI3516CV610_FIXED_3M, "3m",      NULL, 0, 3000000, },
	{ HI3516CV610_FIXED_1P_6M, "1p6m",    NULL, 0, 1600000, },
	{ HI3516CV610_FIXED_1M, "1m",      NULL, 0, 1000000, },
	{ HI3516CV610_FIXED_400K, "400k",    NULL, 0, 400000, },
	{ HI3516CV610_FIXED_100K, "100k",    NULL, 0, 100000, },
};

static const char *fmc_mux_p[] __initdata = {
	"24m", "100m", "148p5m", "198m", "237p5m", "264m", "297m", "396m"
};

static u32 fmc_mux_table[] = {0, 1, 2, 3, 4, 5, 6, 7};

static const char *uart_mux_p[] __initdata = {"100m", "50m", "24m", "3m"};

static u32 uart_mux_table[] = {0, 1, 2, 3};

static const char *i2c_mux_p[] __initdata = {
	"50m", "100m"
};
static u32 i2c_mux_table[] = {0, 1};

static const char *mmc_mux_p[] __initdata = {
	"400k", "25m", "50m", "100m", "150m", "200m"
};
static const char *eth_mux_p[] __initconst = {"61m", "100m"};
static u32 mmc_mux_table[] = {0, 1, 2, 3, 4, 5};
static u32 eth_mux_table[] = {0, 1};

static const char * pwm1_mux_p[] __initdata = {"1m", "24m", "198m"};
static u32 pwm1_mux_table[] = {0, 1, 2};

static struct bsp_mux_clock hi3516cv610_mux_clks[] __initdata = {
	{
		HI3516CV610_FMC_MUX, "fmc_mux", fmc_mux_p, ARRAY_SIZE(fmc_mux_p),
		CLK_SET_RATE_PARENT, 0x3f40, 12, 3, 0, fmc_mux_table,
	},
	{
		HI3516CV610_MMC0_MUX, "mmc0_mux", mmc_mux_p, ARRAY_SIZE(mmc_mux_p),
		CLK_SET_RATE_PARENT, 0x35c0, 24, 3, 0, mmc_mux_table,
	},
	{
		HI3516CV610_MMC1_MUX, "mmc1_mux", mmc_mux_p, ARRAY_SIZE(mmc_mux_p),
		CLK_SET_RATE_PARENT, 0x36c0, 24, 3, 0, mmc_mux_table,
	},
	{
		HI3516CV610_UART0_MUX, "uart_mux0", uart_mux_p, ARRAY_SIZE(uart_mux_p),
		CLK_SET_RATE_PARENT, 0x4180, 12, 2, 0, uart_mux_table,
	},
	{
		HI3516CV610_UART1_MUX, "uart_mux1", uart_mux_p, ARRAY_SIZE(uart_mux_p),
		CLK_SET_RATE_PARENT, 0x4188, 12, 2, 0, uart_mux_table,
	},
	{
		HI3516CV610_UART2_MUX, "uart_mux2", uart_mux_p, ARRAY_SIZE(uart_mux_p),
		CLK_SET_RATE_PARENT, 0x4190, 12, 2, 0, uart_mux_table,
	},
	{
		HI3516CV610_I2C0_MUX, "i2c_mux0", i2c_mux_p, ARRAY_SIZE(uart_mux_p),
		CLK_SET_RATE_PARENT, 0x4280, 12, 1, 0, i2c_mux_table,
	},
	{
		HI3516CV610_I2C1_MUX, "i2c_mux1", i2c_mux_p, ARRAY_SIZE(uart_mux_p),
		CLK_SET_RATE_PARENT, 0x4288, 12, 1, 0, i2c_mux_table,
	},
	{
		HI3516CV610_I2C2_MUX, "i2c_mux2", i2c_mux_p, ARRAY_SIZE(uart_mux_p),
		CLK_SET_RATE_PARENT, 0x4290, 12, 1, 0, i2c_mux_table,
	},
	{
		HI3516CV610_ETH_MUX, "eth_mux", eth_mux_p, ARRAY_SIZE(eth_mux_p),
		CLK_SET_RATE_PARENT, 0x37cc, 7, 1, 0, eth_mux_table,
	},
	{
		HI3516CV610_PWM1_MUX, "pwm1_mux",
		pwm1_mux_p, ARRAY_SIZE(pwm1_mux_p),
		CLK_SET_RATE_PARENT, 0x4598, 12, 2, 0, pwm1_mux_table
	},
};

static struct bsp_fixed_factor_clock hi3516cv610_fixed_factor_clks[] __initdata
	= { };

static struct bsp_gate_clock hi3516cv610_gate_clks[] __initdata = {
	{
		HI3516CV610_FMC_CLK, "clk_fmc", "fmc_mux",
		CLK_SET_RATE_PARENT, 0x3F40, 4, 0,
	},
	{
		HI3516CV610_MMC0_CLK, "clk_mmc0", "mmc0_mux",
		CLK_SET_RATE_PARENT, 0x35c0, 0, 0,
	},
	{
		HI3516CV610_MMC0_HCLK, "hclk_mmc0", "mmc0_mux",
		CLK_SET_RATE_PARENT, 0x35c0, 1, 0,
	},
	{
		HI3516CV610_MMC1_CLK, "clk_mmc1", "mmc1_mux",
		CLK_SET_RATE_PARENT, 0x36c0, 0, 0,
	},
	{
		HI3516CV610_MMC1_HCLK, "hclk_mmc1", "mmc1_mux",
		CLK_SET_RATE_PARENT, 0x36c0, 1, 0,
	},
	{
		HI3516CV610_UART0_CLK, "clk_uart0", "uart_mux0",
		CLK_SET_RATE_PARENT, 0x4180, 4, 0,
	},
	{
		HI3516CV610_UART1_CLK, "clk_uart1", "uart_mux1",
		CLK_SET_RATE_PARENT, 0x4188, 4, 0,
	},
	{
		HI3516CV610_UART2_CLK, "clk_uart2", "uart_mux2",
		CLK_SET_RATE_PARENT, 0x4190, 4, 0,
	},
	{
		HI3516CV610_SPI0_CLK, "clk_spi0", "100m",
		CLK_SET_RATE_PARENT, 0x4480, 4, 0,
	},
	{
		HI3516CV610_SPI1_CLK, "clk_spi1", "100m",
		CLK_SET_RATE_PARENT, 0x4488, 4, 0,
	},
	{
		HI3516CV610_I2C0_CLK, "clk_i2c0", "i2c_mux0",
		CLK_SET_RATE_PARENT, 0x4280, 4, 0,
	},
	{
		HI3516CV610_I2C1_CLK, "clk_i2c1", "i2c_mux1",
		CLK_SET_RATE_PARENT, 0x4288, 4, 0,
	},
	{
		HI3516CV610_I2C2_CLK, "clk_i2c2", "i2c_mux2",
		CLK_SET_RATE_PARENT, 0x4290, 4, 0,
	},
	{
		HI3516CV610_ETH0_CLK, "clk_eth0", "eth_mux",
		CLK_SET_RATE_PARENT, 0x37cc, 1, 0,
	},
	{
		HI3516CV610_FEPHY_CLK, "clk_fephy", "eth_mux",
		CLK_SET_RATE_PARENT, 0x37cc, 2, 0,
	},
	{
		HI3516CV610_EDMAC_AXICLK, "clk_edmac_axi", NULL,
		CLK_SET_RATE_PARENT, 0x2a80, 5, 0,
	},
	{
		HI3516CV610_EDMAC_APBCLK, "clk_edmac_apb", NULL,
		CLK_SET_RATE_PARENT, 0x2a80, 4, 0,
	},
	{
		HI3516CV610_GPIO0_CLK, "clk_gpio0", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 0, 0,
	},
	{
		HI3516CV610_GPIO1_CLK, "clk_gpio1", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 1, 0,
	},
	{
		HI3516CV610_GPIO2_CLK, "clk_gpio2", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 2, 0,
	},
	{
		HI3516CV610_GPIO3_CLK, "clk_gpio3", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 3, 0,
	},
	{
		HI3516CV610_GPIO4_CLK, "clk_gpio4", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 4, 0,
	},
	{
		HI3516CV610_GPIO5_CLK, "clk_gpio5", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 5, 0,
	},
	{
		HI3516CV610_GPIO6_CLK, "clk_gpio6", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 6, 0,
	},
	{
		HI3516CV610_GPIO7_CLK, "clk_gpio7", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 7, 0,
	},
	{
		HI3516CV610_GPIO8_CLK, "clk_gpio8", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 8, 0,
	},
	{
		HI3516CV610_GPIO9_CLK, "clk_gpio9", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 9, 0,
	},
	{
		HI3516CV610_GPIO10_CLK, "clk_gpio10", NULL,
		CLK_SET_RATE_PARENT, 0x4768, 10, 0,
	},
	/* lsadc */
	{
		HI3516CV610_LSADC_CLK, "clk_lsadc", NULL,
		CLK_SET_RATE_PARENT, 0x46c0, 4, 0,
	},
	/* pwm1 */
	{
		HI3516CV610_PWM1_CLK, "clk_pwm1", "pwm1_mux",
		CLK_SET_RATE_PARENT, 0x4598, 4, 0,
	},
	{
		HI3516CV610_TIMER0_APBCLK, "clk_timer0_apb", NULL,
		CLK_SET_RATE_PARENT, 0x4750, 0, 0,
	},
	{
		HI3516CV610_TIMER0, "clk_timer0", NULL,
		CLK_SET_RATE_PARENT, 0x4750, 4, 0,
	},
	{
		HI3516CV610_TIMER1_APBCLK, "clk_timer1_apb", NULL,
		CLK_SET_RATE_PARENT, 0x4754, 0, 0,
	},
	{
		HI3516CV610_TIMER1, "clk_timer1", NULL,
		CLK_SET_RATE_PARENT, 0x4754, 4, 0,
	},
};

static __init struct bsp_clock_data *hi3516cv610_clk_register(
		struct platform_device *pdev)
{
	struct bsp_clock_data *clk_data = NULL;
	int ret;

	clk_data = bsp_clk_alloc(pdev, HI3516CV610_NR_CLKS);
	if (clk_data == NULL)
		return  ERR_PTR(-ENOMEM);

	ret = bsp_clk_register_fixed_rate(hi3516cv610_fixed_rate_clks,
			ARRAY_SIZE(hi3516cv610_fixed_rate_clks), clk_data);
	if (ret)
		return ERR_PTR(ret);

	ret = bsp_clk_register_mux(hi3516cv610_mux_clks,
			ARRAY_SIZE(hi3516cv610_mux_clks), clk_data);
	if (ret)
		goto unregister_fixed_rate;

	ret = bsp_clk_register_fixed_factor(hi3516cv610_fixed_factor_clks,
			ARRAY_SIZE(hi3516cv610_fixed_factor_clks), clk_data);
	if (ret)
		goto unregister_mux;

	ret = bsp_clk_register_gate(hi3516cv610_gate_clks,
			ARRAY_SIZE(hi3516cv610_gate_clks), clk_data);
	if (ret)
		goto unregister_factor;

	ret = of_clk_add_provider(pdev->dev.of_node,
			of_clk_src_onecell_get, &clk_data->clk_data);
	if (ret)
		goto unregister_gate;

	return clk_data;

unregister_gate:
	bsp_clk_unregister_gate(hi3516cv610_gate_clks,
			ARRAY_SIZE(hi3516cv610_gate_clks), clk_data);
unregister_factor:
	bsp_clk_unregister_fixed_factor(hi3516cv610_fixed_factor_clks,
			ARRAY_SIZE(hi3516cv610_fixed_factor_clks), clk_data);
unregister_mux:
	bsp_clk_unregister_mux(hi3516cv610_mux_clks,
			ARRAY_SIZE(hi3516cv610_mux_clks),
			clk_data);
unregister_fixed_rate:
	bsp_clk_unregister_fixed_rate(hi3516cv610_fixed_rate_clks,
			ARRAY_SIZE(hi3516cv610_fixed_rate_clks), clk_data);
	return ERR_PTR(ret);
}

static __init void hi3516cv610_clk_unregister(const struct platform_device *pdev)
{
	struct bsp_crg_dev *crg = platform_get_drvdata(pdev);

	of_clk_del_provider(pdev->dev.of_node);

	bsp_clk_unregister_gate(hi3516cv610_gate_clks,
			ARRAY_SIZE(hi3516cv610_gate_clks), crg->clk_data);

	bsp_clk_unregister_mux(hi3516cv610_mux_clks,
			ARRAY_SIZE(hi3516cv610_mux_clks), crg->clk_data);

	bsp_clk_unregister_fixed_factor(hi3516cv610_fixed_factor_clks,
			ARRAY_SIZE(hi3516cv610_fixed_factor_clks), crg->clk_data);

	bsp_clk_unregister_fixed_rate(hi3516cv610_fixed_rate_clks,
			ARRAY_SIZE(hi3516cv610_fixed_rate_clks), crg->clk_data);
}

static const struct bsp_crg_funcs hi3516cv610_crg_funcs = {
	.register_clks = hi3516cv610_clk_register,
	.unregister_clks = hi3516cv610_clk_unregister,
};

static const char *const sensor0_parents[] = {
	"74p25m", "72m", "54m", "50m", "24m", "37p125m",
	"36m", "27m", "25m", "12m",
};

static u32 sensor0_mux_table[] = { 0, 1, 2, 3, 4, 8, 9, 10, 11, 12 };

static const struct bsp_mux_clock sensor0_mux[] = {
	{
		HI3516CV610_SENSOR0_MUX, "sensor0_mux",
		sensor0_parents, ARRAY_SIZE(sensor0_parents),
		CLK_SET_RATE_PARENT, 0, 12, 4, 0, sensor0_mux_table,
	},
};

static const struct bsp_gate_clock sensor0_gate[] = {
	{
		HI3516CV610_SENSOR0_CLK, "sensor0_clk", "sensor0_mux",
		CLK_SET_RATE_PARENT, 0, 4, 0,
	},
};

static struct bsp_clock_data *hi3516cv610_sensor0_register(struct platform_device *pdev)
{
	struct bsp_clock_data *data;
	int ret;

	data = bsp_clk_alloc(pdev, HI3516CV610_SENSOR0_CLK + 1);
	if (!data)
		return ERR_PTR(-ENOMEM);

	ret = bsp_clk_register_mux(sensor0_mux, ARRAY_SIZE(sensor0_mux), data);
	if (ret)
		return ERR_PTR(ret);

	ret = bsp_clk_register_gate(sensor0_gate, ARRAY_SIZE(sensor0_gate), data);
	if (ret)
		goto unregister_mux;

	ret = of_clk_add_provider(pdev->dev.of_node, of_clk_src_onecell_get,
				  &data->clk_data);
	if (ret)
		goto unregister_gate;

	return data;

unregister_gate:
	bsp_clk_unregister_gate(sensor0_gate, ARRAY_SIZE(sensor0_gate), data);
unregister_mux:
	bsp_clk_unregister_mux(sensor0_mux, ARRAY_SIZE(sensor0_mux), data);
	return ERR_PTR(ret);
}

static void hi3516cv610_sensor0_unregister(const struct platform_device *pdev)
{
	struct bsp_crg_dev *crg = platform_get_drvdata(pdev);

	of_clk_del_provider(pdev->dev.of_node);
	bsp_clk_unregister_gate(sensor0_gate, ARRAY_SIZE(sensor0_gate), crg->clk_data);
	bsp_clk_unregister_mux(sensor0_mux, ARRAY_SIZE(sensor0_mux), crg->clk_data);
}

static const struct bsp_crg_funcs hi3516cv610_sensor0_crg_funcs = {
	.register_clks = hi3516cv610_sensor0_register,
	.unregister_clks = hi3516cv610_sensor0_unregister,
};

static const struct of_device_id hi3516cv610_crg_match_table[] = {
	{
		.compatible = "vendor,hi3516cv610_clock",
		.data = &hi3516cv610_crg_funcs
	},
	{
		.compatible = "hisilicon,hi3516cv610-sensor0-crg",
		.data = &hi3516cv610_sensor0_crg_funcs
	},
	{ }
};
MODULE_DEVICE_TABLE(of, hi3516cv610_crg_match_table);

static int hi3516cv610_crg_probe(struct platform_device *pdev)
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

static int hi3516cv610_crg_remove(struct platform_device *pdev)
{
	struct bsp_crg_dev *crg = platform_get_drvdata(pdev);

	bsp_reset_exit(crg->rstc);
	crg->funcs->unregister_clks(pdev);
	return 0;
}

static struct platform_driver hi3516cv610_crg_driver = {
	.probe          = hi3516cv610_crg_probe,
	.remove     = hi3516cv610_crg_remove,
	.driver         = {
		.name   = "hi3516cv610_clock",
		.of_match_table = hi3516cv610_crg_match_table,
	},
};

static int __init hi3516cv610_crg_init(void)
{
	return platform_driver_register(&hi3516cv610_crg_driver);
}
core_initcall(hi3516cv610_crg_init);

static void __exit hi3516cv610_crg_exit(void)
{
	platform_driver_unregister(&hi3516cv610_crg_driver);
}
module_exit(hi3516cv610_crg_exit);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("HiSilicon Hi3516CV610 CRG Driver");
