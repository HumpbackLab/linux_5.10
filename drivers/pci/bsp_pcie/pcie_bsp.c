/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2023. All rights reserved.
 */

#include "linux/io.h"
#include <linux/init.h>
#include <linux/module.h>
#include <linux/mfd/syscon.h>
#include <linux/of_address.h>
#include <linux/of_pci.h>
#include <linux/platform_device.h>
#include <linux/of_device.h>

#include "pcie_bsp_plat.h"

#ifdef CONFIG_PCIE_WING_EP
extern void wing_pcie_ep_link_down_recover(struct wing_pcie *pci);
#endif

/* wing pcie config sapce only support 32-bit access */
int wing_pcie_read(void __iomem *addr, size_t size, u32 *val)
{
	uintptr_t offset = 0;
	u32 regval;
	u32 mask;

	/* size is the number of bytes. 0x1 is 1 byte;
	 * 0x2 is 2 bytes; 0x4 is 4 bytes */
	if (size != 0x1 && size != 0x2 && size != 0x4) {
		*val = 0;
		return PCIBIOS_BAD_REGISTER_NUMBER;
	}

	if ((uintptr_t)addr & (size - 1)) {
		*val = 0;
		return PCIBIOS_BAD_REGISTER_NUMBER;
	}

	offset = (uintptr_t)addr & 0x03; /* 0x3 is lower 2 bit address mask */
	addr = (void __iomem *)((uintptr_t)addr - offset);

	regval = readl(addr);

	if (size == 0x4) { /* 0x4 is 4 bytes */
		*val = regval;
	} else {
		mask = (1 << (size * 0x8)) - 1; /* 0x8 is 8 bits */
		*val = (regval >> (offset * 0x8)) & mask; /* 0x8 is 8 bits */
	}

	return PCIBIOS_SUCCESSFUL;
}
EXPORT_SYMBOL_GPL(wing_pcie_read);

/* wing pcie config sapce only support 32-bit access */
int wing_pcie_write(void __iomem *addr, size_t size, u32 val)
{
	uintptr_t offset = 0;
	u32 regval;
	u32 mask = 0;

	/* size is the number of bytes. 0x1 is 1 byte;
	 * 0x2 is 2 bytes; 0x4 is 4 bytes */
	if (size != 0x1 && size != 0x2 && size != 0x4)
		return PCIBIOS_BAD_REGISTER_NUMBER;

	if ((uintptr_t)addr & (size - 1))
		return PCIBIOS_BAD_REGISTER_NUMBER;

	offset = (uintptr_t)addr & 0x03; /* 0x3 is lower 2 bit address mask */
	addr = (void __iomem *)((uintptr_t)addr - offset);
	regval = readl(addr);

	if (size == 0x4) { /* 0x4 is 4 bytes */
		regval = val;
	} else {
		mask = (1 << (size * 0x8)) - 1; /* 0x8 is 8 bits */
		regval &= ~(mask << (offset * 0x8)); /* 0x8 is 8 bits */
		regval |= ((val & mask) << (offset * 0x8)); /* 0x8 is 8 bits */
	}

	writel(regval, addr);

	return PCIBIOS_SUCCESSFUL;
}
EXPORT_SYMBOL_GPL(wing_pcie_write);

int wing_pcie_link_up(struct wing_pcie *wp)
{
	u32 reg;

	reg = readl(wp->controller + REG_DL_INT_STATUS);
	if (reg & DL_LINK_UP_STATE) {
		return 1;
	}

	return 0;
}

int wing_pcie_get_driver_name(struct wing_pcie *wp, struct device *dev)
{
	const struct of_device_id *match = NULL;

	match = of_match_device(dev->driver->of_match_table, dev);
	if (match == NULL) {
		pr_err("Get driver match failed\n");
		return -1;
	}

	wp->name = (char *)match->name;

	return 0;
}

void __iomem *wing_pcie_map_resource(struct platform_device *pdev, const char *name)
{
	struct resource *res;
	void __iomem *addr;

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, name);
	if (res == NULL) {
		pr_err("Get reg %s failed\n", name);
		return NULL;
	}

	addr = devm_ioremap(&pdev->dev, res->start, resource_size(res));
	if (IS_ERR_OR_NULL(addr)) {
		pr_err("Ioremap reg %s failed\n", name);
		return NULL;
	}

	return addr;
}

static void wing_pcie_aer_config(struct wing_pcie *wp)
{
	void __iomem *addr = wp->controller;
	unsigned int reg;

	reg = readl(addr + REG_PCIE_ERR_MAPING);
	reg &= ~PCIE_ECS_ERR_MAPING;
	reg &= ~PCIE_SPEC_ERR_MAPING_MSK;
	reg |= PCIE_SPEC_ERR_MAPING;
	writel(reg, addr + REG_PCIE_ERR_MAPING);

	writel(PCIE_PORT0_ENABLE, addr + REG_PCIE_CE_ENA);
	writel(PCIE_PORT0_ENABLE, addr + REG_PCIE_UNF_ENA);
	writel(PCIE_PORT0_ENABLE, addr + REG_PCIE_UF_ENA);
	writel(PCIE_PORT0_ENABLE, addr + REG_PCIE_SIG_SFW_CE_ENA);
	writel(PCIE_PORT0_ENABLE, addr + REG_PCIE_SIG_OS_CE_ENA);

	writel(PCIE_PORT0_ENABLE_MSK, addr + REG_PCIE_CE_MASK);
	writel(PCIE_PORT0_ENABLE_MSK, addr + REG_PCIE_UNF_MASK);
	writel(PCIE_PORT0_ENABLE_MSK, addr + REG_PCIE_UF_MASK);
	writel(PCIE_PORT0_ENABLE_MSK, addr + REG_PCIE_SIG_SFW_CE_MASK);
	writel(PCIE_PORT0_ENABLE_MSK, addr + REG_PCIE_SIG_OS_CE_MASK);

	reg = readl(addr + REG_SYSTEM_ERR_OVERRIDE_CONTROL);
	reg |= SYSTEM_ERR_OVERRIDE_CONTROL_VAL;
	writel(reg, addr + REG_SYSTEM_ERR_OVERRIDE_CONTROL);
}

static void local_int_src_en(struct wing_pcie *wp)
{
	void __iomem *addr = wp->controller;

	writel(PCIE_AP_ENA, addr + REG_PCIE_AP_CE_ENA);
	writel(PCIE_AP_ENA, addr + REG_PCIE_AP_UNF_ENA);
	writel(PCIE_AP_ENA, addr + REG_PCIE_AP_UF_ENA);
	writel(PCIE_AP_ENA, addr + REG_PCIE_AP_NI_ENA);

	writel(PCIE_CORE_ENA, addr + REG_PCIE_CORE_CE_ENA);
	writel(PCIE_CORE_ENA, addr + REG_PCIE_CORE_UNF_ENA);
	writel(PCIE_CORE_ENA, addr + REG_PCIE_CORE_UF_ENA);
	writel(PCIE_CORE_ENA, addr + REG_PCIE_CORE_NI_ENA);
}

static void set_ap_int_msk_inval(struct wing_pcie *wp)
{
	void __iomem *addr = wp->controller;

	writel(PCIE_AP_MASK, addr + REG_PCIE_AP_CE_MASK);
	writel(PCIE_AP_MASK, addr + REG_PCIE_AP_UNF_MASK);
	writel(PCIE_AP_MASK, addr + REG_PCIE_AP_UF_MASK);
	writel(PCIE_AP_MASK, addr + REG_PCIE_AP_NI_MASK);

	writel(PCIE_CORE_MASK, addr + REG_PCIE_CORE_CE_MASK);
	writel(PCIE_CORE_MASK, addr + REG_PCIE_CORE_UNF_MASK);
	writel(PCIE_CORE_MASK, addr + REG_PCIE_CORE_UF_MASK);
	writel(PCIE_CORE_MASK, addr + REG_PCIE_CORE_NI_MASK);

	writel(APB_TIMEOUT_INT_MASK, addr + REG_APB_TIMEOUT_INT_MASK);

	writel(IOB_TX_INT_MSK0, addr + REG_IOB_TX_INT_MSK0);
	writel(IOB_TX_INT_MSK, addr + REG_IOB_TX_INT_MSK1);
	writel(IOB_TX_INT_MSK, addr + REG_IOB_TX_INT_MSK2);
	writel(IOB_TX_INT_MSK, addr + REG_IOB_TX_INT_MSK3);
	writel(IOB_TX_INT_MSK, addr + REG_IOB_TX_INT_MSK4);
	writel(IOB_TX_INT_MSK, addr + REG_IOB_TX_INT_MSK5);

	writel(IOB_RX_INT_MSK, addr + REG_IOB_RX_INT_MSK);

	writel(RBA_INTECC_MASK, addr + REG_RBA_INTECC_MASK);

	writel(DMA_INT_MSK, addr + REG_DMA_QUEUE_INT_MSK);
	writel(DMA_INT_MSK, addr + REG_DMA_QUEUE_ERR_INT_MSK);
	writel(DMA_INT_MSK, addr + REG_DMA_EP_INT_MSK);

	writel(ECC_ERR_MASK, addr + REG_ECC_ERR_MASK);
	writel(ABNORMAL_INT_MASK, addr + REG_ABNORMAL_INT_MASK);
}

static void set_core_int_msk_inval(struct wing_pcie *wp)
{
	void __iomem *addr = wp->controller;

	/* [2:0] is for Port0 {MAC,DL,TL} interrupt mask, now we just have one port */
	wing_pcie_and(~REG_CORE_INT_PORT_MASK, addr + REG_CORE_INT_NFE_MSK_0);
	wing_pcie_and(~REG_CORE_INT_PORT_MASK, addr + REG_CORE_INT_FE_MSK_0);
}

static void set_btm_int_msk_inval(struct wing_pcie *wp)
{
	void __iomem *addr = wp->controller;

	/* DL INTERRUPT MASK */
	writel(DL_INT_MASK, addr + REG_DL_INT_MASK);
	/* MAC INTERRUPT MASK */
	writel(MAC_REG_MAC_INT_MASK, addr + REG_MAC_REG_MAC_INT_MASK);
	/* TL INTERRUPT MASK */
	writel(TL_INT_MASK0, addr + REG_TL_INT_MASK0);
	writel(TL_INT_MASK1, addr + REG_TL_INT_MASK1);
}

void wing_pcie_local_irq_enable(struct wing_pcie *wp)
{
	void __iomem *addr = wp->controller;

	/* RC Receive PCIe AER Msg configuration */
	wing_pcie_aer_config(wp);

	/* step1: Config the mapping register */
	writel(PCIE_ERR_MAPPING(addr + REG_PCIE_ERR_MAPING), addr + REG_PCIE_ERR_MAPING);
	/* step3: Enable local INT source */
	local_int_src_en(wp);

	/* step4: Config AP msk register */
	set_ap_int_msk_inval(wp);

	/* step5 - step9: Config CORE msk register */
	set_core_int_msk_inval(wp);

	/* step11: Config bottom level INT msk registers */
	set_btm_int_msk_inval(wp);
}

int wing_pcie_get_phy_and_clk(struct device *dev, struct wing_pcie *wp)
{
	wp->phy = devm_phy_get(dev, "phy");
	if (IS_ERR_OR_NULL(wp->phy)) {
		pr_err("get phy failed\n");
		return -1;
	}

	wp->clk = devm_clk_get(dev, "ctrl-clk");
	if (IS_ERR_OR_NULL(wp->clk)) {
		pr_err("get clk failed\n");
		return -1;
	}

	return 0;
}

static void wing_pcie_phy_init_prepare(struct wing_pcie *wp)
{
	writel(UPS_CFG0, wp->peri_ctrl + REG_UPS_CFG0);
	writel(PERI_CTRL_0, wp->peri_ctrl + REG_PERI_CTRL_0);
	writel(PERI_COMBOPHY2_CTRL, wp->peri_ctrl + REG_PERI_COMBOPHY2_CTRL);
}

int wing_pcie_clk_phy_init(struct wing_pcie *wp)
{
	int ret;

	wing_pcie_phy_init_prepare(wp);

	ret = phy_power_on(wp->phy);
	if (ret != 0) {
		pr_err("phy power on failed\n");
		return ret;
	}

	ret = clk_prepare_enable(wp->clk);
	if (ret != 0) {
		ret = phy_power_off(wp->phy);
		if (ret != 0)
			pr_err("phy power off failed\n");

		pr_err("controlller clk enable failed\n");
		return ret;
	}

	return 0;
}

int wing_pcie_clk_phy_deinit(struct wing_pcie *wp)
{
	int ret;

	ret = phy_power_off(wp->phy);
	if (ret != 0) {
		pr_err("phy power off failed\n");
		return ret;
	}

	clk_disable_unprepare(wp->clk);

	return 0;
}

void __iomem *wing_pcie_inbound_offset(const struct wing_pcie *wp, int index)
{
	return (wp->controller + AP_IOB_RX_REG_BASE + 0x20 * index); /* ATU OFFSET 0x20 */
}

int wing_pcie_prog_inbound_atu(const struct wing_pcie *wp, int index, int bar, u64 cpu_addr, u32 bar_size,
			       enum wing_pcie_as_type as_type)
{
	void __iomem *offset = wing_pcie_inbound_offset(wp, bar);
	u32 val;

	/* PF mode */
	pr_info("index = %d, cpu_addr = 0x%llx, bar = %d\n", index, cpu_addr, bar);
	wing_pcie_and((u32)~IOB_RXATU_FUNC_MODE, offset + REG_IOB_RXATU_CONTROL0);
	wing_pcie_or(bar, offset + REG_IOB_RXATU_CONTROL1);
	writel(lower_32_bits(cpu_addr), offset + REG_IOB_RXATU_TAR_ADDR_L);
	writel(upper_32_bits(cpu_addr), offset + REG_IOB_RXATU_TAR_ADDR_H);
	writel(bar_size, offset + REG_IOB_RXATU_REGION_SIZE);

	val = readl(offset + REG_IOB_RXATU_TAR_ADDR_L);
	pr_info("cpu_addr = 0x%x\n", val);

	wing_pcie_or(IOB_RXATU_ENABLE, offset + REG_IOB_RXATU_CONTROL0);
	val = readl(offset + REG_IOB_RXATU_TAR_ADDR_L);
	pr_info("cpu_addr = 0x%x\n", val);

	return 0;
}

void __iomem *wing_pcie_outbound_offset(const struct wing_pcie *wp, int index)
{
	return (wp->controller + AP_IOB_TX_REG_BASE + 0x20 * index); /* ATU OFFSET 0x20 */
}

void wing_pcie_prog_outbound_atu(const struct wing_pcie *wp, int index, int type, u64 cpu_addr, u64 pci_addr, u32 size)
{
	void __iomem *offset = wing_pcie_outbound_offset(wp, index);

	wing_pcie_and((u32)~IOB_TXATU_ENABLE, offset + REG_IOB_TXATU_CONTROL_0);

	if (strncmp(wp->name, "pcie_ep", strlen(wp->name)) == 0)
		wing_pcie_or(IOB_TXATU_WORK_MODE, offset + REG_IOB_TXATU_CONTROL_0);
	else
		wing_pcie_and((u32)~IOB_TXATU_WORK_MODE, offset + REG_IOB_TXATU_CONTROL_0);

	writel(size, offset + REG_IOB_TXATU_REGION_SIZE);
	writel(lower_32_bits(cpu_addr), offset + REG_IOB_TXATU_BASE_ADDR_L);
	writel(upper_32_bits(cpu_addr), offset + REG_IOB_TXATU_BASE_ADDR_H);
	writel(lower_32_bits(pci_addr), offset + REG_IOB_TXATU_TAR_ADDR_L);
	writel(upper_32_bits(pci_addr), offset + REG_IOB_TXATU_TAR_ADDR_H);

	wing_pcie_or(IOB_TXATU_ENABLE, offset + REG_IOB_TXATU_CONTROL_0);
}

void wing_pcie_limit_speed(const struct wing_pcie *wp)
{
	wing_pcie_mask_or(wp->controller + REG_LINK_CTRL_STATUS2, TARGET_LINK_SPEED_MASK, 0, wp->speed);
}

#ifdef PCIE_DEBUG
struct agentdrv_ltssm_state_t {
	unsigned int statue;
	const char *str;
};

struct agentdrv_ltssm_state_t g_ltssm_state_enum[] = {
	{0x0, "ltssm_init"},
	{0x1, "reset_pipe_afifo"},
	{0x2, "detect_quiet"},
	{0x3, "detect_active"},
	{0x4, "detect_wait"},
	{0x5, "detect_pwr_p0"},
	{0x6, "poll_active"},
	{0x7, "poll_config"},
	{0x8, "poll_comp"},
	{0x9, "config_lw_str"},
	{0xa, "config_lw_acc"},
	{0xb, "config_ln_wait"},
	{0xc, "config_ln_acc"},
	{0xd, "config_complete"},
	{0xe, "config_idle1"},
	{0xf, "config_idle2"},
	{0x10, "l0"},
	{0x11, "rx_l0s"},
	{0x14, "tx_l0s_entry"},
	{0x15, "tx_l0s_idle"},
	{0x16, "tx_l0s_fts"},
	{0x17, "l1"},
	{0x18, "l2"},
	{0x19, "tx_beacon_begin"},
	{0x1a, "tx_beacon_end"},
	{0x20, "recovery_lock"},
	{0x21, "recovery_cfg"},
	{0x22, "recovery_speed"},
	{0x23, "recovery_idle1"},
	{0x24, "recovery_idle2"},
	{0x25, "recovery_eq_p0"},
	{0x26, "recovery_eq_p1"},
	{0x27, "recovery_eq_p2"},
	{0x28, "recovery_eq_p3"},
	{0x30, "tx_eios_st"},
	{0x31, "change_rate_gen1"},
	{0x32, "change_power"},
	{0x33, "hot_reset"},
	{0x34, "disable_phase1"},
	{0x35, "disable_phase2"},
	{0x38, "loopback_entry"},
	{0x39, "loopback_active"},
	{0x3a, "oopback_exit"},
};

const char *get_ltssm_states(uint32_t statue)
{
	int i;
	for (i = 0; i < sizeof(g_ltssm_state_enum); i++) {
		if (g_ltssm_state_enum[i].statue == statue)
			return g_ltssm_state_enum[i].str;
	}
	return "";
}

#define LTSSM_TRACE_DUMP_TITLE                                                 \
	"id |64:48  |47:32  |31|30|29|28|27|26|25|24"                                \
	"|23|22|21:20|19:12|11:10|9:6|5:0  ltssm_state\n"

static void ltssm_trace_dump(struct wing_pcie *wp)
{
	u32 regval;
	u32 output1;
	u32 output2;
	int i;

	pr_err("\n\n\n-------------------------------------pcie ltssm trace dump--------------------------------------\n\n");
	regval = readl(wp->controller + REG_MAC_REG_LTSSM_TRACER_LAST_ADDR);
	pr_err("LTSSM_TRACER_LAST_ADDR value(before): %u\n\n", regval);
	pr_err(LTSSM_TRACE_DUMP_TITLE);

	for (i = 0; i < 64; i++) { /* read 64 times */
		uint64_t val;
		regval = readl(wp->controller + REG_MAC_REG_LTSSM_TRACERADDR);
		regval &= ~LTSSM_TRACER_RADDR_MASK;
		regval |= i;
		writel(regval, wp->controller + REG_MAC_REG_LTSSM_TRACERADDR);
		output1 = readl(wp->controller + REG_LTSSM_TRACER_OUTPUT_1);
		output2 = readl(wp->controller + REG_LTSSM_TRACER_OUTPUT_2);
		val = ((uint64_t)output2 << 32) | output1;
		printk("%02d |0x%04x |0x%04x |%llu |%llu |%llu |%llu |%llu |%llu |%llu |%llu |%llu "
			 "|%llu |0x%llx  |0x%02x |0x%llx  |0x%x|0x%02llx:%s\n",
			 i,
			 (unsigned int)(val >> 48) & 0xffff,
			 (unsigned int)(val >> 32) & 0xffff,
			 (val >> 31) & 0x1,
			 (val >> 30) & 0x1,
			 (val >> 29) & 0x1,
			 (val >> 28) & 0x1,
			 (val >> 27) & 0x1,
			 (val >> 26) & 0x1,
			 (val >> 25) & 0x1,
			 (val >> 24) & 0x1,
			 (val >> 23) & 0x1,
			 (val >> 22) & 0x1,
			 (val >> 20) & 0x3,
			 (unsigned int)(val >> 12) & 0x7f,
			 (((val >> 20) & 0x3) << 2) | ((unsigned int)(val >> 10) & 0x3),
			 (unsigned int)(val >> 6) & 0xf,
			 val & 0x3f,
			 get_ltssm_states(output1 & LTSSM_STATE)); /* LTSSM_STATE mask is 0x2a */
	}

	regval = readl(wp->controller + REG_MAC_REG_LTSSM_TRACER_LAST_ADDR);
	pr_err("\nLTSSM_TRACER_LAST_ADDR value(after): %u\n\n\n", regval);
}

static void wing_pcie_linkdown_work_handler(struct work_struct *work)
{
	struct wing_pcie *wp = container_of(work, struct wing_pcie, linkdown_work);

	if (wp->ops->linkdown_dump != NULL) {
		wp->ops->linkdown_dump(wp);
	} else {
		ltssm_trace_dump(wp);
	}
}
#endif

static void wing_ap_iob_rx_irq_handler(struct wing_pcie *wp)
{
	u32 val;

	val = readl(wp->controller + REG_IOB_RX_INT_STATUS);
	if (val) {
		pr_err("IOB RX irq is %08x\n", val);
		writel(val, wp->controller + REG_IOB_RX_INT_STATUS);
	}
}

static void wing_ap_iob_tx_irq_handler(struct wing_pcie *wp)
{
	u32 val;

	val = readl(wp->controller + REG_IOB_TX_INT_STATUS0);
	if (val) {
		pr_err("IOB TX0 irq is %08x\n", val);
		writel(val, wp->controller + REG_IOB_TX_INT_STATUS0);
	}

	val = readl(wp->controller + REG_IOB_TX_INT_STATUS1);
	if (val) {
		pr_err("IOB TX1 irq is %08x\n", val);
		writel(val, wp->controller + REG_IOB_TX_INT_STATUS1);
	}

	val = readl(wp->controller + REG_IOB_TX_INT_STATUS2);
	if (val) {
		pr_err("IOB TX2 irq is %08x\n", val);
		writel(val, wp->controller + REG_IOB_TX_INT_STATUS2);
	}

	val = readl(wp->controller + REG_IOB_TX_INT_STATUS3);
	if (val) {
		pr_err("IOB TX3 irq is %08x\n", val);
		writel(val, wp->controller + REG_IOB_TX_INT_STATUS3);
	}

	val = readl(wp->controller + REG_IOB_TX_INT_STATUS4);
	if (val) {
		pr_err("IOB TX4 irq is %08x\n", val);
		writel(val, wp->controller + REG_IOB_TX_INT_STATUS4);
	}

	val = readl(wp->controller + REG_IOB_TX_INT_STATUS5);
	if (val) {
		pr_err("IOB TX5 irq is %08x\n", val);
		writel(val, wp->controller + REG_IOB_TX_INT_STATUS5);
	}
}

static void wing_ap_top_irq_handler(struct wing_pcie *wp)
{
	u32 val;

	val = readl(wp->controller + REG_APB_TIMEOUT_INT_STATUS);
	if (val) {
		pr_err("ap top irq is %08x\n", val);
		writel(val, wp->controller + REG_APB_TIMEOUT_INT_STATUS);
	}
}

static void wing_ap_int_irq_handler(struct wing_pcie *wp)
{
	u32 val;

	val = readl(wp->controller + REG_ABNORMAL_INT_STS);
	if (val) {
		pr_err("ap int irq is %08x\n", val);
		writel(val, wp->controller + REG_ABNORMAL_INT_STS);
	}

	val = readl(wp->controller + REG_ECC_ERR_INT_SRC_STS);
	if (val) {
		pr_err("ap err int is %08x\n", val);
		writel(val, wp->controller + REG_ECC_ERR_INT_SRC_STS);
	}
}

static void wing_ap_ni_irq_handler(struct wing_pcie *wp)
{
	u32 status;

	/* AP NI IRQ CHECK */
	status = readl(wp->controller + REG_PCIE_AP_NI_STATUS);
	if (status) {
		if (status & AP_IOB_RX_SOURCE)
			wing_ap_iob_rx_irq_handler(wp);
		if (status & AP_IOB_TX_SOURCE)
			wing_ap_iob_tx_irq_handler(wp);
		if (status & AP_TOP_SOURCE)
			wing_ap_top_irq_handler(wp);
		if (status & AP_INT_SOURCE)
			wing_ap_int_irq_handler(wp);

		writel(status, wp->controller + REG_PCIE_AP_NI_STATUS);
	}
}

static void wing_ap_ce_irq_handler(struct wing_pcie *wp)
{
	u32 status;

	/* AP CE IRQ CHECK */
	status = readl(wp->controller + REG_PCIE_AP_CE_STATUS);
	if (status) {
		pr_err("ap ce irq is %08x\n", status);
		if (status & AP_IOB_RX_SOURCE)
			wing_ap_iob_rx_irq_handler(wp);
		if (status & AP_IOB_TX_SOURCE)
			wing_ap_iob_tx_irq_handler(wp);
		if (status & AP_TOP_SOURCE)
			wing_ap_top_irq_handler(wp);
		if (status & AP_INT_SOURCE)
			wing_ap_int_irq_handler(wp);

		writel(status, wp->controller + REG_PCIE_AP_CE_STATUS);
	}
}

static void wing_ap_unf_irq_handler(struct wing_pcie *wp)
{
	u32 status;

	/* AP UNF IRQ CHECK */
	status = readl(wp->controller + REG_PCIE_AP_UNF_STATUS);
	if (status) {
		pr_err("ap unf irq is %08x\n", status);
		if (status & AP_IOB_RX_SOURCE)
			wing_ap_iob_rx_irq_handler(wp);
		if (status & AP_IOB_TX_SOURCE)
			wing_ap_iob_tx_irq_handler(wp);
		if (status & AP_TOP_SOURCE)
			wing_ap_top_irq_handler(wp);
		if (status & AP_INT_SOURCE)
			wing_ap_int_irq_handler(wp);

		writel(status, wp->controller + REG_PCIE_AP_UNF_STATUS);
	}
}

static void wing_ap_uf_irq_handler(struct wing_pcie *wp)
{
	u32 status;

	/* AP UF IRQ CHECK */
	status = readl(wp->controller + REG_PCIE_AP_UF_STATUS);
	if (status) {
		pr_err("ap uf irq is %08x\n", status);
		if (status & AP_IOB_RX_SOURCE)
			wing_ap_iob_rx_irq_handler(wp);
		if (status & AP_IOB_TX_SOURCE)
			wing_ap_iob_tx_irq_handler(wp);
		if (status & AP_TOP_SOURCE)
			wing_ap_top_irq_handler(wp);
		if (status & AP_INT_SOURCE)
			wing_ap_int_irq_handler(wp);

		writel(status, wp->controller + REG_PCIE_AP_UF_STATUS);
	}
}

void wing_ap_irq_handler(struct wing_pcie *wp)
{
	wing_ap_ce_irq_handler(wp);
	wing_ap_unf_irq_handler(wp);
	wing_ap_uf_irq_handler(wp);
}

static void wing_core_tl_int_irq_handler(struct wing_pcie *wp)
{
	u32 val;

	val = readl(wp->controller + REG_TL_INT_STATUS0);
	if (val) {
		pr_err("core tl int0 is %08x\n", val);
		writel(val, wp->controller + REG_TL_INT_STATUS0);
	}

	val = readl(wp->controller + REG_TL_INT_STATUS1);
	if (val) {
		pr_err("core tl int1 is %08x\n", val);
		writel(val, wp->controller + REG_TL_INT_STATUS1);
	}
}

static void wing_core_dl_int_irq_handler(struct wing_pcie *wp)
{
	u32 val;

	val = readl(wp->controller + REG_DL_INT_STATUS);
	if (val) {
		pr_err("core dl int is %08x\n", val);
		if (val & DL_LINK_UP_STATE)
			val &= ~DL_LINK_UP_STATE;

		writel(val, wp->controller + REG_DL_INT_STATUS);
		if (val & DL_DOWN_INT_STATUS) {
			schedule_work(&wp->linkdown_work);
#ifdef CONFIG_PCIE_WING_EP
			if (strncmp(wp->name, "pcie_ep", strlen(wp->name)) == 0) {
				wing_pcie_ep_link_down_recover(wp);
				wing_pcie_local_irq_enable(wp);
			}
#endif
		}
	}
}

static void wing_core_mac_int_irq_handler(struct wing_pcie *wp)
{
	u32 val;

	val = readl(wp->controller + REG_MAC_INT_STATUS);
	if (val) {
		pr_err("core mac int is %08x\n", val);
		writel(val, wp->controller + REG_MAC_INT_STATUS);
	}
}

static void wing_core_ni_irq_handler(struct wing_pcie *wp)
{
	u32 status;
	u32 core_val;

	/* CORE NI IRQ CHECK */
	status = readl(wp->controller + REG_PCIE_CORE_NI_STATUS);
	if (status) {
		core_val = readl(wp->controller + REG_CORE_INT_NI_STATUS_0);
		if (core_val) {
			if (core_val & CORE_TL_INT_SOURCE)
				wing_core_tl_int_irq_handler(wp);
			if (core_val & CORE_DL_INT_SOURCE)
				wing_core_dl_int_irq_handler(wp);
			if (core_val & CORE_MAC_INT_SOURCE)
				wing_core_mac_int_irq_handler(wp);
		}
		writel(core_val, wp->controller + REG_CORE_INT_NI_STATUS_0);

		writel(status, wp->controller + REG_PCIE_CORE_NI_STATUS);
	}
}

static void wing_core_ce_irq_handler(struct wing_pcie *wp)
{
	u32 status;
	u32 core_val;

	/* CORE CE IRQ CHECK */
	status = readl(wp->controller + REG_PCIE_CORE_CE_STATUS);
	if (status) {
		core_val = readl(wp->controller + REG_CORE_INT_CE_STATUS_0);
		if (core_val) {
			if (core_val & CORE_TL_INT_SOURCE)
				wing_core_tl_int_irq_handler(wp);
			if (core_val & CORE_DL_INT_SOURCE)
				wing_core_dl_int_irq_handler(wp);
			if (core_val & CORE_MAC_INT_SOURCE)
				wing_core_mac_int_irq_handler(wp);
		}
		writel(core_val, wp->controller + REG_CORE_INT_CE_STATUS_0);
		pr_err("core ce irq is %08x\n", core_val);

		writel(status, wp->controller + REG_PCIE_CORE_CE_STATUS);
	}
}

static void wing_core_unf_irq_handler(struct wing_pcie *wp)
{
	u32 status;
	u32 core_val;

	/* CORE UNF IRQ CHECK */
	status = readl(wp->controller + REG_PCIE_CORE_UNF_STATUS);
	if (status) {
		core_val = readl(wp->controller + REG_CORE_INT_NFE_STATUS_0);
		if (core_val) {
			if (core_val & CORE_TL_INT_SOURCE)
				wing_core_tl_int_irq_handler(wp);
			if (core_val & CORE_DL_INT_SOURCE)
				wing_core_dl_int_irq_handler(wp);
			if (core_val & CORE_MAC_INT_SOURCE)
				wing_core_mac_int_irq_handler(wp);
		}
		writel(core_val, wp->controller + REG_CORE_INT_NFE_STATUS_0);
		pr_err("core unf irq is %08x\n", core_val);

		writel(status, wp->controller + REG_PCIE_CORE_UNF_STATUS);
	}
}

static void wing_core_uf_irq_handler(struct wing_pcie *wp)
{
	u32 status;
	u32 core_val;

	/* CORE UF IRQ CHECK */
	status = readl(wp->controller + REG_PCIE_CORE_UF_STATUS);
	if (status) {
		core_val = readl(wp->controller + REG_CORE_INT_FE_STATUS_0);
		if (core_val) {
			if (core_val & CORE_TL_INT_SOURCE)
				wing_core_tl_int_irq_handler(wp);
			if (core_val & CORE_DL_INT_SOURCE)
				wing_core_dl_int_irq_handler(wp);
			if (core_val & CORE_MAC_INT_SOURCE)
				wing_core_mac_int_irq_handler(wp);
		}
		writel(core_val, wp->controller + REG_CORE_INT_FE_STATUS_0);
		pr_err("core uf irq is %08x\n", core_val);

		writel(status, wp->controller + REG_PCIE_CORE_UF_STATUS);
	}
}

void wing_core_irq_handler(struct wing_pcie *wp)
{
	wing_core_ce_irq_handler(wp);
	wing_core_unf_irq_handler(wp);
	wing_core_uf_irq_handler(wp);
}

void wing_pcie_ni_irq_handler(struct wing_pcie *wp)
{
	wing_core_ni_irq_handler(wp);
	wing_ap_ni_irq_handler(wp);
}

void wing_pcie_aer_irq_handler(struct wing_pcie *wp)
{
	u32 val;

	val = readl(wp->controller + REG_PCIE_CE_STATUS);
	if (val)
		writel(val, wp->controller + REG_PCIE_CE_STATUS);

	val = readl(wp->controller + REG_PCIE_UNF_STATUS);
	if (val)
		writel(val, wp->controller + REG_PCIE_UNF_STATUS);

	val = readl(wp->controller + REG_PCIE_UF_STATUS);
	if (val)
		writel(val, wp->controller + REG_PCIE_UF_STATUS);

	wing_ap_irq_handler(wp);
	wing_core_irq_handler(wp);
}

void wing_pcie_setup_irq_mask(struct wing_pcie *wp)
{
	reg_set(wp->controller + 0x08000, 0x00188800);
	reg_set(wp->controller + 0x08100, 0x3ff);
	reg_set(wp->controller + 0x08104, 0x3ff);
	reg_set(wp->controller + 0x08108, 0x3ff);
	reg_set(wp->controller + 0x0810c, 0x3ff);
	reg_set(wp->controller + 0x08110, 0x0);
	reg_set(wp->controller + 0x08114, 0x0);
	reg_set(wp->controller + 0x08118, 0x0);
	reg_set(wp->controller + 0x0811c, 0x0);
	reg_set(wp->controller + 0x07414, 0x0);
	reg_set(wp->controller + 0x5e574, 0x0);
	reg_set(wp->controller + 0x5e594, 0x0);
	reg_set(wp->controller + 0x5e544, 0x0);
	reg_set(wp->controller + 0x5e564, 0x0);
	reg_set(wp->controller + 0x5e584, 0x0);
	reg_set(wp->controller + 0x5e5a4, 0x0);
	reg_set(wp->controller + 0x5e5b4, 0x0);
	reg_set(wp->controller + 0x5e5c4, 0x0);
	reg_set(wp->controller + 0x5e5d4, 0x0);
	reg_set(wp->controller + 0x5e5e4, 0x0);
	reg_set(wp->controller + 0x30940, 0x0);
	reg_set(wp->controller + 0x12044, 0x0);
	reg_set(wp->controller + 0x12144, 0x0);
	reg_set(wp->controller + 0x12244, 0x0);
	reg_set(wp->controller + 0x12344, 0x0);
	reg_set(wp->controller + 0x12444, 0x0);
	reg_set(wp->controller + 0x12544, 0x0);
	reg_set(wp->controller + 0x12644, 0x0);
	reg_set(wp->controller + 0x12744, 0x0);
	reg_set(wp->controller + 0x12844, 0x0);
	reg_set(wp->controller + 0x12944, 0x0);
	reg_set(wp->controller + 0x12a44, 0x0);
	reg_set(wp->controller + 0x12b44, 0x0);
	reg_set(wp->controller + 0x12c44, 0x0);
	reg_set(wp->controller + 0x12d44, 0x0);
	reg_set(wp->controller + 0x12e44, 0x0);
	reg_set(wp->controller + 0x12f44, 0x0);
	reg_set(wp->controller + 0x1204c, 0x0);
	reg_set(wp->controller + 0x1214c, 0x0);
	reg_set(wp->controller + 0x1224c, 0x0);
	reg_set(wp->controller + 0x1234c, 0x0);
	reg_set(wp->controller + 0x1244c, 0x0);
	reg_set(wp->controller + 0x1254c, 0x0);
	reg_set(wp->controller + 0x1264c, 0x0);
	reg_set(wp->controller + 0x1274c, 0x0);
	reg_set(wp->controller + 0x1284c, 0x0);
	reg_set(wp->controller + 0x1294c, 0x0);
	reg_set(wp->controller + 0x12a4c, 0x0);
	reg_set(wp->controller + 0x12b4c, 0x0);
	reg_set(wp->controller + 0x12c4c, 0x0);
	reg_set(wp->controller + 0x12d4c, 0x0);
	reg_set(wp->controller + 0x12e4c, 0x0);
	reg_set(wp->controller + 0x12f4c, 0x0);
	reg_set(wp->controller + 0x10024, 0x0);
	reg_set(wp->controller + 0x1018c, 0x3);
}
