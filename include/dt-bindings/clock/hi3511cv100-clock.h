/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2023. All rights reserved.
 */

#ifndef __DTS_HI3511CV100_CLOCK_H
#define __DTS_HI3511CV100_CLOCK_H

/* clk in HI3511CV100 CRG */
#define HI3511CV100_FIXED_1200M                 1
#define HI3511CV100_FIXED_400M                  2
#define HI3511CV100_FIXED_300M                  3
#define HI3511CV100_FIXED_267M                  4
#define HI3511CV100_FIXED_219M                  5
#define HI3511CV100_FIXED_200M                  6
#define HI3511CV100_FIXED_198M                  7
#define HI3511CV100_FIXED_150M                  8
#define HI3511CV100_FIXED_120M                  9
#define HI3511CV100_FIXED_100M                  10
#define HI3511CV100_FIXED_61M                   11
#define HI3511CV100_FIXED_50M                   12
#define HI3511CV100_FIXED_25M                   13
#define HI3511CV100_FIXED_24M                   14
#define HI3511CV100_FIXED_12M                   14
#define HI3511CV100_FIXED_6M                    15
#define HI3511CV100_FIXED_3M                    16
#define HI3511CV100_FIXED_1M                    17
#define HI3511CV100_FIXED_400K                  18
#define HI3511CV100_FIXED_100K                  19

/* mux clocks */
#define HI3511CV100_FMC_MUX                     20
#define HI3511CV100_UART0_MUX                   21
#define HI3511CV100_UART1_MUX                   22
#define HI3511CV100_UART2_MUX                   23
#define HI3511CV100_UART3_MUX                   24
#define HI3511CV100_I2C0_MUX                    25
#define HI3511CV100_I2C1_MUX                    26
#define HI3511CV100_I2C2_MUX                    27
#define HI3511CV100_I2C3_MUX                    28
#define HI3511CV100_SPI0_MUX                    29
#define HI3511CV100_SPI1_MUX                    30
#define HI3511CV100_MMC0_MUX                    31
#define HI3511CV100_MMC1_MUX                    32
#define HI3511CV100_MMC2_MUX                    33
#define HI3511CV100_ETH_MUX                     34
#define HI3511CV100_USB2_MUX                    35

/* gate clocks */
#define HI3511CV100_UART0_CLK                   36
#define HI3511CV100_UART1_CLK                   37
#define HI3511CV100_UART2_CLK                   38
#define HI3511CV100_UART3_CLK                   39
#define HI3511CV100_FMC_CLK                     40
#define HI3511CV100_ETH0_CLK                    41
#define HI3511CV100_EDMAC_AXICLK                42
#define HI3511CV100_EDMAC_APBCLK                43
#define HI3511CV100_SPI0_CLK                    44
#define HI3511CV100_SPI1_CLK                    45
#define HI3511CV100_MMC0_CLK                    46
#define HI3511CV100_MMC1_CLK                    47
#define HI3511CV100_MMC2_CLK                    48
#define HI3511CV100_I2C0_CLK                    49
#define HI3511CV100_I2C1_CLK                    50
#define HI3511CV100_I2C2_CLK                    51
#define HI3511CV100_I2C3_CLK                    52
#define HI3511CV100_USB_CTRL0_UTMI_CLK          53
#define HI3511CV100_USB_CTRL0_BUS_CLK           54
#define HI3511CV100_USB_CTRL0_SYS_CLK           55
#define HI3511CV100_USB_CTRL0_REF_CLK           56
#define HI3511CV100_USB_CTRL0_SUSPEND_CLK       57
#define HI3511CV100_USB_CTRL0_FREE_CLK          58
#define HI3511CV100_MMC0_HCLK                   59
#define HI3511CV100_MMC1_HCLK                   60
#define HI3511CV100_ETH0_MACIF_CLK              61
#define HI3511CV100_GPIO0_CLK                   62
#define HI3511CV100_GPIO1_CLK                   63
#define HI3511CV100_GPIO2_CLK                   64
#define HI3511CV100_GPIO3_CLK                   65
#define HI3511CV100_GPIO4_CLK                   66
#define HI3511CV100_GPIO5_CLK                   67
#define HI3511CV100_GPIO6_CLK                   68
#define HI3511CV100_GPIO7_CLK                   69
#define HI3511CV100_GPIO8_CLK                   70
#define HI3511CV100_GPIO9_CLK                   71
#define HI3511CV100_GPIO10_CLK                  72
#define HI3511CV100_SYSAXI_CLK                  73
#define HI3511CV100_SYSAPB_CLK                  74
#define HI3511CV100_PWM0_CLK                    75
#define HI3511CV100_PWM0_MUX                    76
#define HI3511CV100_ETH1_CLK                    77
#define HI3511CV100_ETH1_MACIF_CLK              78
#define HI3511CV100_LSADC_CLK                   79
#define HI3511CV100_USB2_PHY0_PLL_CLK           80
#define HI3511CV100_USB2_PHY0_XTAL_CLK          81
#define HI3511CV100_USB2_PHY1_PLL_CLK           82
#define HI3511CV100_USB2_PHY1_XTAL_CLK          83
#define HI3511CV100_USB_CTRL0_PCS_MCLKA_CLK     84
#define HI3511CV100_USB_CTRL0_PCS_MCLKB_CLK     85
#define HI3511CV100_USB_CTRL0_PCS_RX0_CLK       86
#define HI3511CV100_USB_CTRL0_PCS_APB_CLK       87
#define HI3511CV100_ETH0_MACIF_SRC_CLK_500M     88
#define HI3511CV100_ETH0_MACIF_SRC_CLK_50M      89
#define HI3511CV100_ETH1_MACIF_SRC_CLK_500M     90
#define HI3511CV100_ETH1_MACIF_SRC_CLK_50M      91

#define HI3511CV100_USB_CTRL1_UTMI_CLK 92
#define HI3511CV100_USB_CTRL1_BUS_CLK 93
#define HI3511CV100_USB_CTRL1_SYS_CLK 94
#define HI3511CV100_USB_CTRL1_REF_CLK 95
#define HI3511CV100_USB_CTRL1_SUSPEND_CLK 96
#define HI3511CV100_USB_CTRL1_FREE_CLK 97
#define HI3511CV100_USB_CTRL1_PCS_MCLKA_CLK 98
#define HI3511CV100_USB_CTRL1_PCS_MCLKB_CLK 99
#define HI3511CV100_USB_CTRL1_PCS_RX0_CLK 100
#define HI3511CV100_USB_CTRL1_PCS_APB_CLK 101

#define HI3511CV100_NR_CLKS                     128

#endif
