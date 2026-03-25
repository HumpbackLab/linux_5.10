/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2023. All rights reserved.
 */

#include "asm/delay.h"
#include "asm/io.h"
#include "linux/delay.h"
#include "linux/dev_printk.h"
#include "linux/err.h"
#include "linux/phy/phy.h"
#include "pcie_bsp_plat.h"
#include "pcie_phy_bsp.h"

#define OTP_SOC_FUSE_REG3 (0x002C)

#define OTP_SOC_FUSE_REG0 (0x001C)

#define OTP_ATE_DATA_REG4 (0x0120)

#define OTP_4BIT_ALIGNED_LOCKABLE_1 (0x0008)

#define OTP_SOC_FUSE_REG1 (0x0020)

#define OTP_4BIT_ALIGNED_LOCKABLE (0x0004)

typedef union {
	struct {
		u32 chip_life_cycle : 4; /* [3:0] */
		u32 rma_re_enable : 4; /* [7:4] */
		u32 shadow_check_enable : 4; /* [11:8] */
		u32 clr_router_test_disable : 4; /* [15:12] */
		u32 tee_dec_enable : 4; /* [19:16] */
		u32 ree_dec_enable : 4; /* [23:20] */
		u32 otp_pcie_addr_width : 1; /* [24:24] */
		u32 otp_pcie_bar_size : 2; /* [27:25] */
		u32 reserved : 1; /* [27:27] */
		u32 wakeup_check_en : 4; /* [31:28] */
	} bits;
	u32 u32;
} otp_4bit_aligned_lockable; /* 0x4 */

typedef union {
	struct {
		u32 otp_usb_vid : 16; /* [15:0] */
		u32 otp_h10cc_rev_addr2 : 16; /* [31:16] */
	} bits;
	u32 u32;
} otp_soc_fuse_reg1; /* 0x20 */

typedef union {
	struct {
		u32 soc_tee_verify_enable : 4; /* [3:0] */
		u32 reserved : 12; /* [15:4] */
		u32 otp_h10cc_rev_addr1 : 16; /* [31:16] */
	} bits;
	u32 u32;
} otp_4bit_aligned_lockable_1; /* 0x8 */

typedef union {
	struct {
		u32 otp_pcie_8g_eq_fix_lp_tx_preset : 4; /* [3:0] */
		u32 otp_pcie_8g_eq_fix_lp_tx_sel : 1; /* [4] */
		u32 reserved : 19; /* [23:5] */
		u32 svb_delta_media : 8; /* [31:24] */
	} bits;
	u32 u32;
} otp_ate_data_4; /* 0x120 */

typedef union {
	struct {
		u32 h10cc_selfboot_trim0_low : 9; /* [8:0] */
		u32 otp_h10cc_alway_x2_en : 1; /* [9] */
		u32 h10cc_selfboot_trim0_high : 22; /* [31:10] */
	} bits;
	u32 u32;
} otp_soc_fuse_reg3; /* 0x2c */

typedef union {
	struct {
		u32 otp_pll_ldo_vset_in : 7; /* [6:0] */
		u32 otp_pll_ldo_vset_in_sel : 1; /* [7] */
		u32 otp_dpll_recfg_enable : 1; /* [8] */
		u32 otp_epll_recfg_enable : 1; /* [9] */
		u32 otp_pcie_filter_disable : 1; /* [10] */
		u32 otp_pciec_linkdown_rst_en : 1; /* [11] */
		u32 otp_h10cc_rev_addr1_en2 : 1; /* [12] */
		u32 otp_h10cc_rev_addr1_en3 : 1; /* [13] */
		u32 otp_h10cc_rev_addr2_en2 : 1; /* [14] */
		u32 otp_h10cc_rev_addr2_en3 : 1; /* [15] */
		u32 reserved : 1; /* [16] */
		u32 h10cc_sram_clear_size_sel : 1; /* [17] */
		u32 otp_pcie_disable : 1; /* [18] */
		u32 otp_pcie_reinitial : 1; /* [19] */
		u32 otp_pll_ldo_delay_value : 2; /* [21:20] */
		u32 otp_h10cc_rev_addr1_en1 : 1; /* [22] */
		u32 otp_h10cc_rev_addr2_en1 : 1; /* [23] */
		u32 otp_kgd_vendor_sel : 3; /* [26:24] */
		u32 otp_kgd_enable : 1; /* [27] */
		u32 uart0_disable : 1; /* [28] */
		u32 uart1_disable : 1; /* [29] */
		u32 uart2_disable : 1; /* [30] */
		u32 uart3_disable : 1; /* [31] */
	} bits;
	u32 u32;
} otp_soc_fuse_reg0; /* 0x1c */

static u32 otp_get_pciec_linkdown_rst_en(const struct wing_pcie *wp)
{
	otp_soc_fuse_reg0 soc_fuse_reg0;
	soc_fuse_reg0.u32 = reg_get(wp->otpc_base + OTP_SOC_FUSE_REG0);
	return soc_fuse_reg0.bits.otp_pciec_linkdown_rst_en;
}

typedef union {
	struct {
		u32 iddq_hisi_core : 9; /* [8:0] */
		u32 iddq_hisi_media : 9; /* [17:9] */
		u32 reserved : 2; /* [19:18] */
		u32 pcie_speed_limit_en : 1; /* [20] */
		u32 pcie_speed_limit_speed : 1; /* [21] */
		u32 hpm_hisi_core_svt_0 : 10; /* [31:22] */
	} bits;
	u32 u32;
} otp_ate_data_2; /* 0x118 */

#define OTP_ATE_DATA_REG2 0x0118

static void pcie_pcs_init(const struct wing_pcie *wp)
{
#ifdef CFG_FPGA_VERIFY
	reg_setbits(wp->controller + PCS_TIMER_CFG, 0, BITWIDTH20, 0x4709);
	if (wp->lanes == X2_LANE) {
		reg_setbits(wp->controller + SDS_CFG_REG_LANE_NUM0, 30,
			    BITWIDTH2, 0x0);
		reg_setbits(wp->controller + SDS_CFG_REG_LANE_NUM1, 30,
			    BITWIDTH2, 0x0);
		reg_setbits(wp->controller + SDS_CFG_REG_LANE_NUM0, 28,
			    BITWIDTH2, 0x0);
		reg_setbits(wp->controller + SDS_CFG_REG_LANE_NUM1, 28,
			    BITWIDTH2, 0x0);
	} else if (wp->lanes == X1_LANE) {
		reg_setbits(wp->controller + SDS_CFG_REG_LANE_NUM0, 30,
			    BITWIDTH2, 0x0);
		reg_setbits(wp->controller + SDS_CFG_REG_LANE_NUM0, 28,
			    BITWIDTH2, 0x0);
	}
#endif

	reg_setbits(wp->controller + PCS_GLB_ICG_EN, 13, BITWIDTH1, 0x0);

	reg_setbits(wp->controller + PCS_LOW_PWR_CTRL, 0, BITWIDTH1, 0x1);
	return;
}

#define SYS_CTRL_REG_BASE 0x11020000
#define SYS_CTRL_REG_SIZE 0x4000

#define DEEMPH_SEL_REG 0x18
#define DEEMPH_SEL_BIT 6
#define DEEMPH_SEL_WIDTH 1

#ifndef CFG_FPGA_VERIFY
static int get_demph_sel(struct wing_pcie *wp)
{
	void *sys_ctrl_reg = devm_ioremap(wp->dev, SYS_CTRL_REG_BASE, SYS_CTRL_REG_SIZE);
	u32 val;

	if (IS_ERR_OR_NULL(sys_ctrl_reg)) {
		dev_err(wp->dev, "map ahb misc error\n");
		return -1;
	}

	val = reg_getbits(sys_ctrl_reg + DEEMPH_SEL_REG, DEEMPH_SEL_BIT, DEEMPH_SEL_WIDTH);
	devm_iounmap(wp->dev, sys_ctrl_reg);
	return val;
}
#endif /* ifndef CFG_FPGA_VERIFY */

static void pcie_mac_init(struct wing_pcie *wp)
{
	reg_setbits(wp->controller + MAC_REG_ADJ_HILINK_MODE_EN, 0, BITWIDTH6, 0x8);
	reg_setbits(wp->controller + MAC_REG_EQ_FIX_LP_TX_PRESET, 0, BITWIDTH4, wp->pcie_preset);

	if (wp->pciec_mode == PCIE_RC) {
		reg_setbits(wp->controller + MAC_ENTER_LPBK_DISABLE, 9, 1, 0x1);
		reg_setbits(wp->controller + MAC_ENTER_LPBK_DISABLE, 8, 1, 0x1);

		reg_setbits(wp->controller + MAC_REG_EQ_PHASE23_TIMEOUT_VAL, 0,
			    8, 0x20);
		reg_setbits(wp->controller + MAC_REG_EQ_PHASE23_TIMEOUT_VAL, 8,
			    8, 0x18);

		reg_setbits(wp->controller + MAC_REG_WAIT_LINK_NUM_TIMER, 0, 11,
			    0x1f4);

		reg_setbits(wp->controller + MAC_WAIT_LANE_NUM_TIMER, 0, 11,
			    0x190);
	} else {
		reg_setbits(wp->controller + MAC_LANE_NUM_WAIT_TIMER, 16,
			    BITWIDTH11, 0x1f4);
	}

#ifdef CFG_EDA_VERIFY
	/* 15 */
	reg_setbits(MAC_LANE_NUM_ACC_TIMER, 0, BITWIDTH11, 0x3);
#endif

#ifdef CFG_FPGA_VERIFY
	/* 16 */
	reg_setbits(wp->controller + MAC_CDC_DPTX_FIFO_THRES, 24, BITWIDTH5,
		    0xd);
	/* 17 */
	reg_setbits(wp->controller + MAC_REG_USE_FIX_CORE_CLK_EN, 8, BITWIDTH5,
		    0x1);
#endif
#ifdef CFG_FPGA_VERIFY
	/* 20 */
	reg_setbits(wp->controller + MAC_REG_USE_FIX_CORE_CLK_EN, 0, BITWIDTH1,
		    0x1);
	/* 20 */
	reg_setbits(wp->controller + MAC_ENTER_LPBK_DISABLE, 28, BITWIDTH1,
		    0x1);
#endif

#ifdef CFG_FPGA_VERIFY
	/* 21 */
	reg_setbits(wp->controller + EP_LINK_CAPBILITY, 4, BITWIDTH6, 0x2);
#else
	/* 21 */
	if (wp->lanes == X2_LANE) {
		reg_setbits(wp->controller + EP_LINK_CAPBILITY, 4, BITWIDTH6,
			    0x2);
	} else if (wp->lanes == X1_LANE) {
		reg_setbits(wp->controller + EP_LINK_CAPBILITY, 4, BITWIDTH6,
			    0x1);
	}
#endif

#ifndef CFG_FPGA_VERIFY
	/* 23 */
	// serdes phy preset
	if (wp->pciec_mode == PCIE_RC) {
		reg_setbits(wp->controller + 0x4031c, 0, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40320, 0, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40324, 0, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40328, 0, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x4032c, 0, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40330, 0, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40334, 0, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40338, 0, 4, wp->pcie_preset);

		reg_setbits(wp->controller + 0x4031c, 16, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40320, 16, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40324, 16, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40328, 16, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x4032c, 16, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40330, 16, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40334, 16, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40338, 16, 4, wp->pcie_preset);

		reg_setbits(wp->controller + 0x4031c, 8, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40320, 8, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40324, 8, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40328, 8, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x4032c, 8, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40330, 8, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40334, 8, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40338, 8, 4, wp->pcie_preset);

		reg_setbits(wp->controller + 0x4031c, 24, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40320, 24, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40324, 24, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40328, 24, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x4032c, 24, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40330, 24, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40334, 24, 4, wp->pcie_preset);
		reg_setbits(wp->controller + 0x40338, 24, 4, wp->pcie_preset);
	}
#endif

#ifdef CFG_FPGA_VERIFY
	reg_setbits(wp->controller + MAC_LTSSM_CRTL_INFER_ELECIDLE, 8,
		    BITWIDTH4, 0xf);
	reg_setbits(wp->controller + MAC_RCV_EIOS_TO_ELEIDLE_DLY, 0, BITWIDTH8,
		    0x2);
#endif

#ifdef CFG_FPGA_VERIFY
	reg_setbits(wp->controller + MAC_REG_PIPE_MODE_SEL, 0, BITWIDTH8, 0xff);
	reg_setbits(wp->controller + MAC_REQ_EIOS_TO_ELEIDLE_DELAY, 8,
		    BITWIDTH8, 0x8);
#endif

#ifndef CFG_FPGA_VERIFY
	/* 40 */
	reg_setbits(wp->controller + MAC_LTSSM_CRTL_INFER_ELECIDLE, 3,
		    BITWIDTH1, 0x1);
#endif

#ifdef CFG_FPGA_VERIFY
	/* 42 */
	reg_setbits(wp->controller + MAC_POWERDOWN_VALUE, 20, BITWIDTH4, 0x2);
	reg_setbits(wp->controller + MAC_POWERDOWN_VALUE, 28, BITWIDTH4, 0x0);
#endif

#ifndef CFG_FPGA_VERIFY
	/* 47 */
	reg_setbits(wp->controller + MAC_LTSSM_CRTL_INFER_ELECIDLE, 7,
		    BITWIDTH1, 0x0);

	/* 60 */
	if (wp->pciec_mode == PCIE_RC)
		reg_setbits(wp->controller + GEN2_DEEMPH, 6, 1,
			    get_demph_sel(wp) == 0 ? 0x1 : 0x0);
#endif
	return;
}

#define PCIE_ADDR_WIDTH_64 0b1

#define PCIE_BAR_SIZE_1M 0b1

static void config_barsize_addrwidth(const struct wing_pcie *wp)
{
	otp_4bit_aligned_lockable otp_value_4bit;

	/* bar_size = [8M, 4M, 2M, 1M] */
	u32 bar_size_otps[] = {
		0x7fffff,
		0x3fffff,
		0x1fffff,
		0xfffff,
	};

	otp_value_4bit.u32 = reg_get(wp->otpc_base + OTP_4BIT_ALIGNED_LOCKABLE);

	if (otp_value_4bit.bits.otp_pcie_addr_width == PCIE_ADDR_WIDTH_64) {
		writel(0x0, wp->controller + 0x31014);
		writel(0x0, wp->controller + 0x3101c);
		writel(0x0, wp->controller + 0x31024);
		writel(0x4, wp->controller + 0x40010);
		writel(0x0, wp->controller + 0x40014);
		writel(0x4, wp->controller + 0x40018);
		writel(0x0, wp->controller + 0x4001c);
		writel(0x4, wp->controller + 0x40020);
		writel(0x0, wp->controller + 0x40024);
	}

	writel(bar_size_otps[otp_value_4bit.bits.otp_pcie_bar_size],
	       wp->controller + 0x31010);
}

static void pcie_dl_init(struct wing_pcie *wp)
{
	/* 1 */
	if (wp->pciec_mode == PCIE_RC)
		reg_setbits(wp->controller + INIT_FC_SEND_EN, 0, 1, 0x0);
	return;
}

#define __1KB 0x1000
static void pcie_tl_init(const struct wing_pcie *wp)
{
	/* 15 */
	if (wp->pciec_mode == PCIE_EP)
		reg_setbits(wp->controller + MSI_CAP_HEADER, 8, BITWIDTH8,
			    0xb0);
	/* 24 */
#ifdef CFG_FPGA_VERIFY
	if (wp->pciec_mode == PCIE_RC)
		reg_setbits(wp->controller + REG_LINK_CAPBILITY, 0, 4, 0x1);
#endif
	/* 30 */
	reg_setbits(wp->controller + DEVICE_CAPBILITY, 0, BITWIDTH3, 0x1);
	/* 38 */
	if (wp->pciec_mode == PCIE_RC) {
		reg_setbits(wp->controller + SLOT_CTRL_STATUS, 8, 2, 0x3);
		reg_setbits(wp->controller + SLOT_CTRL_STATUS, 6, 2, 0x3);
		reg_setbits(wp->controller + ROOT_CTRL_STATUS, 16, 1, 0x1);
		/* step 44? */
	}

	/* 48 */
	reg_setbits(wp->controller + UNCR_ERR_MASK, 26, BITWIDTH1, 0x0);
	/* 48 */
	reg_setbits(wp->controller + L1PM_CAP_HEADER, 16, BITWIDTH4, 0x1);
	/* 59 */
	reg_setbits(wp->controller + PFN_TLRX_ERR_FILT, 0, BITWIDTH1, 0x0);

	if (wp->pciec_mode == PCIE_EP)
		config_barsize_addrwidth(wp);
	return;
}

typedef union {
	struct {
		u32 dpll_fbdiv : 12; /* [11:0] */
		u32 dpll_refdiv : 6; /* [17:12] */
		u32 reserved : 2; /* [19:18] */
		u32 dpll_pd : 1; /* [20] */
		u32 dpll_foutvcopd : 1; /* [21] */
		u32 dpll_fout4phasepd : 1; /* [22] */
		u32 dpll_postdivpd : 1; /* [23] */
		u32 dpll_dacpd : 1; /* [24] */
		u32 dpll_dsmpd : 1; /* [25] */
		u32 dpll_bypass : 1; /* [26] */
		u32 dpll_foutvco2xpd : 1; /* [27] */
	} bits;
	u32 u32;
} dpll_cfg1;

typedef union {
	struct {
		u32 dpll_frac : 24; // [23:0]
		u32 dpll_postdiv1 : 3; // [26:24]
		u32 resetved : 1; // [27]
		u32 dpll_postdiv2 : 3; // [30:28]
	} bits;
	u32 u32;
} dpll_cfg0;

#define DPLL_CRG0 0x80
#define DPLL_CRG1 0x84
#define SOC_CRG_MUX 0x2000
#define DDRAXI_CKSEL 12
#define DDRAXI_CKSEL_WIDTH 2
#define CKSEL_532M 0b10
#define CKSEL_666M 0b11
#define AP_1US_TIMER_THRSH_WIDTH 11

void ap_1us_timer_thrsh_cfg(const struct wing_pcie *wp)
{
	unsigned long long freq;
	void __iomem *crg;
	u32 mux;
	dpll_cfg1 cfg1;
	dpll_cfg0 cfg0;
	crg = ioremap(0x11010000, 0x4000);
	mux = reg_getbits(crg + SOC_CRG_MUX, DDRAXI_CKSEL, DDRAXI_CKSEL_WIDTH);
	cfg1.u32 = reg_get(crg + DPLL_CRG1);
	cfg0.u32 = reg_get(crg + DPLL_CRG0);

	if (mux == 0x3) {
		freq = 24 * cfg1.bits.dpll_fbdiv +
		       ((24 * cfg0.bits.dpll_frac) >> 24);
		do_div(freq, cfg0.bits.dpll_postdiv2 * cfg0.bits.dpll_postdiv1 *
				     cfg1.bits.dpll_refdiv);
	} else if (mux == 0x2) {
		freq = 48 * cfg1.bits.dpll_fbdiv +
		       ((48 * cfg0.bits.dpll_frac) >> 24);
		do_div(freq, (5 * cfg1.bits.dpll_refdiv));
	} else {
		freq = 24;
	}

	reg_setbits(wp->controller + AP_1US_TIMER_THRSH, 0, BITWIDTH11, freq);
	iounmap(crg);
}

static void pcie_ap_init(const struct wing_pcie *wp)
{
	ap_1us_timer_thrsh_cfg(wp);
	return;
}

static void pcie_rate_ver_cfg(const struct wing_pcie *wp)
{
	reg_setbits(wp->controller + EP_DEVICE_CAPABILITY, 31, BITWIDTH1, 0x0);
	reg_setbits(wp->controller + EP_DEVICE_CAPABILITY, 17, BITWIDTH1, 0x0);
	reg_setbits(wp->controller + EP_DEVICE_CAPABILITY, 16, BITWIDTH1, 0x0);
	reg_setbits(wp->controller + EP_DEVICE_CAPABILITY, 14, BITWIDTH2, 0x0);
	reg_setbits(wp->controller + EP_DEVICE_CTRL2, 12, BITWIDTH1, 0x0);
	reg_setbits(wp->controller + EP_LINK_CAPABILITY2, 31, BITWIDTH1, 0x0);
	reg_setbits(wp->controller + EP_LINK_CAPABILITY2, 24, BITWIDTH1, 0x0);
	reg_setbits(wp->controller + EP_LINK_CAPABILITY2, 23, BITWIDTH1, 0x0);
	reg_setbits(wp->controller + EP_LINK_CAPABILITY2, 16, BITWIDTH7, 0x0);
	reg_setbits(wp->controller + EP_LINK_CAPABILITY2, 9, BITWIDTH7, 0x0);
	reg_setbits(wp->controller + EP_LINK_CAPABILITY2, 1, BITWIDTH7, 0x7);
#ifdef CFG_FPGA_VERIFY
	reg_setbits(wp->controller + EP_LINK_CAPBILITY, 0, BITWIDTH4, 0x1);
	reg_setbits(wp->controller + EP_LINK_CAPABILITY2, 1, BITWIDTH7, 0x1);
#else
	if (wp->speed == PCIE_GEN1) {
		reg_setbits(wp->controller + EP_LINK_CAPBILITY, 0,
		BITWIDTH4, 0x1);
	} else if (wp->speed == PCIE_GEN2) {
		reg_setbits(wp->controller + EP_LINK_CAPBILITY, 0,
		BITWIDTH4, 0x2);
	} else {
		reg_setbits(wp->controller + EP_LINK_CAPBILITY, 0,
		BITWIDTH4, 0x3);
	}
#endif
	if (wp->pciec_mode == PCIE_EP) {
		reg_setbits(wp->controller + EPF_SRIOV_CAP, 2, BITWIDTH1, 0x0);
		reg_setbits(wp->controller + EPF_SRIOV_CTRL, 5, BITWIDTH1, 0x0);
		reg_setbits(wp->controller + EPF_ATS_CAP_CTRL, 6, BITWIDTH1,
			    0x0);
		reg_setbits(wp->controller + EPF_PME_CAP_HEADER, 20, BITWIDTH1,
			    0x0);
	}
	reg_setbits(wp->controller + EP_LINK_CONTROL3_REGISTER, 9, BITWIDTH7,
		    0x0);
	reg_set(wp->controller + EP_DL_FEATURE_CAP_REG04, 0x0);
	reg_setbits(wp->controller + EP_ADVACD_CAP_CTRL, 12, BITWIDTH1, 0x0);
	reg_setbits(wp->controller + TL_CFGSPACE_SEL, 15, BITWIDTH1, 0x0);
	if (wp->pciec_mode == PCIE_EP) {
		reg_setbits(wp->controller + UNCR_ERR_MASK, 26, BITWIDTH1, 0x0);
	}
	reg_setbits(wp->controller + TL_CFG_HCK_EN, 2, BITWIDTH1, 0x1);
	return;
}

static void pcie_clock_gating_open(const struct wing_pcie *wp)
{
	reg_setbits(wp->controller + AP_SUB_ICG_EN, 0, BITWIDTH1, 0x1);
	reg_setbits(wp->controller + DLPHY_PMT_ICG_EN_CTRL, 0, BITWIDTH1, 0x1);
	reg_set(wp->controller + TL_ICG_SW_CTRL, 0xFFFFFFFF);
	reg_set(wp->controller + DFX_ICG_CTRL, 0x0001FFFF);
	reg_set(wp->controller + MAC_ICG_EN_CTRL, 0xFFFFFFFF);
	reg_setbits(wp->controller + PCS_GLB_ICG_EN, 0, BITWIDTH22, 0x3FFFFF);
	return;
}

static void pcie_clock_gating_close(const struct wing_pcie *wp)
{
	reg_setbits(wp->controller + AP_SUB_ICG_EN, 0, BITWIDTH1, 0x0);
	reg_setbits(wp->controller + DLPHY_PMT_ICG_EN_CTRL, 0, BITWIDTH1, 0x0);
	reg_set(wp->controller + TL_ICG_SW_CTRL, 0x0);
	reg_set(wp->controller + DFX_ICG_CTRL, 0x0);
	reg_set(wp->controller + MAC_ICG_EN_CTRL, 0x0);
	reg_setbits(wp->controller + PCS_GLB_ICG_EN, 0, BITWIDTH22, 0x0);
	return;
}

static void pcie_ip_init0(const struct wing_pcie *wp)
{
	/* 1 */
	reg_setbits(wp->controller + PCIE_CORE_PHY_COM_SFT_RST, 0, BITWIDTH1,
		    0x0);
#ifdef CFG_FPGA_VERIFY
	/* 3 */
	reg_setbits(wp->controller + CORE_GLB_MISC_0, 16, BITWIDTH16, 0x0);
	/* 3 */
	reg_setbits(wp->controller + CORE_GLB_MISC_0, 0, BITWIDTH1, 0x1);
#endif
#ifdef CFG_EDA_VERIFY
	reg_setbits(wp->controller + TURBO_SIM_SEL, 0, BITWIDTH1, 0x1);
#endif
	/* 6 */
	reg_setbits(wp->controller + PCS_SOFT_REST, 24, BITWIDTH8, 0x0);
	/* 6 */
	reg_setbits(wp->controller + PCS_SOFT_REST, 16, BITWIDTH8, 0x0);
	/* 11 */
	reg_setbits(wp->controller + PCS_SOFT_REST, 0, BITWIDTH16, 0x0);
	/* 12 */
	reg_setbits(wp->controller + PCIE_CORE_TL_COM_SFT_RST, 0, BITWIDTH1,
		    0x0);
	/* 13 */
	reg_setbits(wp->controller + PORT_RESET, 0, BITWIDTH16, 0x0);
	/* 13 */
	reg_setbits(wp->controller + PORT_RESET, 16, BITWIDTH16, 0x0);
	/* 13 */
	reg_setbits(wp->controller + PHY_RESET, 0, BITWIDTH16, 0x0);
	/* 14 */
	reg_setbits(wp->controller + AP_AXI_SYN_RST, 0, BITWIDTH1, 0x0);
	/* 14 */
	reg_setbits(wp->controller + AP_APB_SYN_RST, 0, BITWIDTH1, 0x0);
	/* 15 */
	reg_setbits(wp->controller + GLB_PCIEC_MODE_SEL, 0, BITWIDTH16,
		    wp->pciec_mode == PCIE_EP ? 0x0 : 0x1);
	return;
}

static void pcie_ip_init1(const struct wing_pcie *wp)
{
	/* 23 */
	if (wp->pciec_mode == PCIE_EP) {
		if (otp_get_pciec_linkdown_rst_en(wp) == 1) {
			reg_setbits(wp->controller + PCIE_LINK_DOWN_CLR_PORT_EN,
				    0, BITWIDTH16, 0x1);
		} else {
			reg_setbits(wp->controller + PCIE_LINK_DOWN_CLR_PORT_EN,
				    0, BITWIDTH16, 0x0);
		}
	}
	/* 24 */
	reg_setbits(wp->controller + PCIE_LINK_DOWN_RST_EN, 0, BITWIDTH16, 0x1);
	return;
}

static void pcie_ip_init2(const struct wing_pcie *wp)
{
	/* 27 */
	reg_setbits(wp->controller + CORE_GLOBAL_CTRL_REG_PORT_EN, 0,
		    BITWIDTH16, 0x1);
	/* 28 */
	reg_setbits(wp->controller + REG_AP_PORT_EN, 0, BITWIDTH16, 0x1);
	return;
}

int pcie_controller_init(struct wing_pcie *wp)
{
	pcie_ip_init0(wp);
	pcie_pcs_init(wp);
	pcie_mac_init(wp);
	pcie_dl_init(wp);
	pcie_tl_init(wp);
	pcie_ap_init(wp);
	pcie_rate_ver_cfg(wp);
	pcie_ip_init1(wp);
	pcie_clock_gating_open(wp);
	pcie_ip_init2(wp);
	return 0;
}

void pcie_unreset_clk_tx_en(const struct wing_pcie *wp)
{
	return;
}

void pcie_dma_reset_cfg(const struct wing_pcie *wp)
{
	int i, j;
	void *ahb_eco_reg0 = ioremap(0x10270000, 0x1000);
	for (i = 0; i < 16; i++) {
		bool is_dma_reset = false;
		for (j = 0; j < 3; j++) {
			/* step2 */
			reg_setbits(wp->controller + DMA_QUEUE_CTRL0 +
					    i * 0x100,
				    4, BITWIDTH1, 0x1);
			/* step2 */
			reg_setbits(wp->controller + DMA_QUEUE_CTRL0 +
					    i * 0x100,
				    0, BITWIDTH1, 0x0);
			/* step4 */
			reg_setbits(wp->controller + DMA_QUEUE_CTRL0 +
					    i * 0x100,
				    0, BITWIDTH1, 0x0);
			/* step4 */
			reg_setbits(wp->controller + DMA_QUEUE_SQ_TAIL_PTR +
					    i * 0x100,
				    0, BITWIDTH16, 0x0);
			/* step4 */
			reg_setbits(wp->controller + DMA_QUEUE_CQ_HEAD_PTR +
					    i * 0x100,
				    0, BITWIDTH16, 0x0);
			/* step4 */
			reg_setbits(wp->controller + DMA_QUEUE_CTRL1 +
					    i * 0x100,
				    0, BITWIDTH1, 0x1);
			udelay(1);
			if (reg_getbits(wp->controller + DMA_QUEUE_FSM_STS +
						i * 0x100,
					0, BITWIDTH4) == 0x0 &&
			    reg_getbits(wp->controller + DMA_QUEUE_FSM_STS +
						i * 0x100,
					4, BITWIDTH1) == 0x1) {
				is_dma_reset = true;
				break;
			}
		}
		if (is_dma_reset == false) {
			reg_setbits(ahb_eco_reg0, i, BITWIDTH1, 0x1);
		}
	}
	iounmap(ahb_eco_reg0);
}

void pcie_port_soft_reset_cfg(const struct wing_pcie *wp)
{
	int i = 0;
	void *ahb_eco_reg0 = ioremap(0x10270000, 0x1000);
	/* 4 */
	reg_setbits(wp->controller + CORE_INT_NI_MSK, 0, BITWIDTH24, 0);
	reg_setbits(wp->controller + CORE_INT_CE_MSK, 0, BITWIDTH24, 0);
	reg_setbits(wp->controller + CORE_INT_NFE_MSK, 0, BITWIDTH24, 0);
	reg_setbits(wp->controller + CORE_INT_FE_MSK, 0, BITWIDTH24, 0);
	/* 6 */
	reg_setbits(wp->controller + CORE_GLOBAL_CTRL_REG_PORT_EN, 0,
		    BITWIDTH16, 0);
	/* 7 */
	/* wait Port IDLE done */
	for (; i < 1000; i++) {
		if (reg_getbits(wp->controller + PCIE_PORT_IDLE_ST, 19,
				BITWIDTH1) == 0x1) {
			break;
		}
#ifndef CFG_EDA_VERIFY
		mdelay(1);
#else
		udelay(100);
#endif
	}
	if (i >= 1000) {
		reg_setbits(ahb_eco_reg0, 0, BITWIDTH1, 0x1);
	}
	/* 8: */
	reg_set(wp->controller + MAC_REG_MAC_INT_STATUS, 0);
	reg_set(wp->controller + DL_INT_STATUS, 0);
	if (wp->lanes == X2_LANE) {
		reg_setbits(wp->controller + LANE_INTR_STATUS0, 0, BITWIDTH16,
			    0);
		reg_setbits(wp->controller + LANE_INTR_STATUS1, 0, BITWIDTH16,
			    0);
	} else if (wp->lanes == X1_LANE) {
		reg_setbits(wp->controller + LANE_INTR_STATUS0, 0, BITWIDTH16,
			    0);
	}

	reg_set(wp->controller + TL_INT_STATUS0, 0);
	reg_set(wp->controller + TL_INT_STATUS1, 0);
	reg_setbits(wp->controller + CORE_INT_NI_STATUS, 0, BITWIDTH24, 0);
	reg_setbits(wp->controller + CORE_INT_CE_STATUS, 0, BITWIDTH24, 0);
	reg_setbits(wp->controller + CORE_INT_NFE_STATUS_0, 0, BITWIDTH24, 0);
	reg_setbits(wp->controller + CORE_INT_FE_STATUS_0, 0, BITWIDTH24, 0);
	/* 9 */
	pcie_dma_reset_cfg(wp);
	/* 10 */
	reg_setbits(wp->controller + REG_AP_PORT_EN, 0, BITWIDTH16, 0);
	/* 11 */
	reg_setbits(wp->controller + PORT_SFT_RST, 0, BITWIDTH16, 1);
	/* 12 */
	reg_setbits(wp->controller + PHY_RESET, 0, BITWIDTH16, 1);
	/* 13 */
	reg_setbits(wp->controller + PCS_LANE_SFT_RST, 0, BITWIDTH16, 1);
	/* 14 */
	reg_setbits(wp->controller + AP_CAP_TL_REG_RST, 0, BITWIDTH16, 1);
	/* 15 */
	reg_setbits(wp->controller + AP_CFGSPACE_RST, 0, BITWIDTH16, 1);
	iounmap(ahb_eco_reg0);
}

void pcie_port_soft_reset_func(const struct wing_pcie *wp)
{
	pcie_clock_gating_close(wp);
	pcie_port_soft_reset_cfg(wp);
}

static int get_phy_mode(struct wing_pcie *wp)
{
	u32 val;
	void *sys_ctrl_reg = devm_ioremap(wp->dev, 0x11020000, 0x4000);

	if (IS_ERR_OR_NULL(sys_ctrl_reg)) {
		dev_err(wp->dev, "map ahb misc error\n");
		return -1;
	}

	val = reg_getbits(sys_ctrl_reg + 0x18, 16, 2);
	devm_iounmap(wp->dev, sys_ctrl_reg);

	switch (val) {
	case 0x0:
		wp->lanes = X2_LANE;
		break;
	case 0x1:
		wp->lanes = X1_LANE;
		break;
	default:
		dev_err(wp->dev, "error ups mode %d\n", val);
		return -1;
	}

	return 0;
}

int pcie_phy_init(struct wing_pcie *wp)
{
	void *ahb_misc = devm_ioremap(wp->dev, 0x10270000, 0x4000);

	if (IS_ERR_OR_NULL(ahb_misc)) {
		dev_err(wp->dev, "map ahb misc error\n");
		return -1;
	}

	/* step1.2 */
	wp->phy = devm_phy_get(wp->dev, "phy");
	if (IS_ERR(wp->phy)) {
		dev_err(wp->dev, "can not get 10cc phy\n");
		return -1;
	}

	if (phy_power_on(wp->phy)) {
		dev_err(wp->dev, "phy power on failed\n");
	}

	if (wp->lanes == X1_LANE)
		dev_info(wp->dev, "select x1 lane\n");
	else
		dev_info(wp->dev, "select x2 lane\n");

	/* pcie controller init cfg */
	if (pcie_controller_init(wp) != 0) {
		iounmap(ahb_misc);
		return -1;
	}

	reg_setbits(ahb_misc + PCIE_INIT_STATUS, 0, BITWIDTH1, 1);
	iounmap(ahb_misc);
	return 0;
}

int wing_pcie_port_init(struct wing_pcie *wp)
{
	void __iomem *crg;
	int ret;
	int count = 0;

	if (get_phy_mode(wp) == -1) {
		dev_err(wp->dev, "error phy mode\n");
		return -1;
	}

	crg = ioremap(0x11010000, 0x4000);

	if (wp->lanes == X1_LANE) {
		writel(0x22200, crg + 0x3A50);
		writel(0x4444ffff, crg + 0x3A48);
		writel(0x711, crg + 0x3A4C);
	} else {
		writel(0x0, crg + 0x3A50);
		writel(0x4cccffff, crg + 0x3A48);
		writel(0x733, crg + 0x3A4C);
	}

	iounmap(crg);

	ret = pcie_phy_init(wp);
	if (ret != 0)
		return ret;

	wing_pcie_setup_irq_mask(wp);

	while (reg_getbits(wp->controller + 0x60000 + 0x088, 18, 1) != 0x1) {
		count++;
		if (count >= 100)
			break;
		msleep(1);
	}
	return 0;
}
