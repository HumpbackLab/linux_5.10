/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2023. All rights reserved.
 */

#include "mach_common.h"

#include <asm/smp_scu.h>
#include <linux/of_address.h>

#ifdef CONFIG_SMP

#define CORE_SRST_REQ BIT(0)
#define REG_CPU1_RST 0x204C
#define REG_CPU2_RST 0x2050
#define REG_CPU3_RST 0x2054

void hi35xx_set_cpu(unsigned int cpu, bool enable)
{
	struct device_node *np = NULL;
	unsigned int regval;
	void __iomem *crg_base;

	np = of_find_compatible_node(NULL, NULL, "vendor,hi3511cv100_clock");
	if (!np) {
		pr_err("failed to find hisilicon clock node\n");
		return;
	}

	crg_base = of_iomap(np, 0);
	if (!crg_base) {
		pr_err("failed to map address\n");
		return;
	}

	if (enable) {
		/* clear the slave cpu reset */
		if (cpu == 0x1) {
			regval = readl(crg_base + REG_CPU1_RST);
			regval &= ~CORE_SRST_REQ;
			writel(regval, (crg_base + REG_CPU1_RST));
		}
		if (cpu == 0x2) {
			regval = readl(crg_base + REG_CPU2_RST);
			regval &= ~CORE_SRST_REQ;
			writel(regval, (crg_base + REG_CPU2_RST));
		}
		if (cpu == 0x3) {
			regval = readl(crg_base + REG_CPU3_RST);
			regval &= ~CORE_SRST_REQ;
			writel(regval, (crg_base + REG_CPU3_RST));
		}
	} else {
		if (cpu == 0x1) {
			regval = readl(crg_base + REG_CPU1_RST);
			regval |= CORE_SRST_REQ;
			writel(regval, (crg_base + REG_CPU1_RST));
		}
		if (cpu == 0x2) {
			regval = readl(crg_base + REG_CPU2_RST);
			regval |= CORE_SRST_REQ;
			writel(regval, (crg_base + REG_CPU2_RST));
		}
		if (cpu == 0x3) {
			regval = readl(crg_base + REG_CPU3_RST);
			regval |= CORE_SRST_REQ;
			writel(regval, (crg_base + REG_CPU3_RST));
		}
	}
}

#define TEE_GEN_REG0     0x500
#define REG_START_WARM_ENTRYPOINT TEE_GEN_REG0


void hi35xx_set_entrypoint(phys_addr_t jumpaddr)
{
	struct device_node *np;
	void *sysctrl_reg_base;

	np = of_find_compatible_node(NULL, NULL, "vendor,sysctrl");
	sysctrl_reg_base = of_iomap(np, 0);

	writel(jumpaddr, sysctrl_reg_base + REG_START_WARM_ENTRYPOINT);
}

#endif
