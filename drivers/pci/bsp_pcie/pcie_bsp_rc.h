/* Copyright (c) HiSilicon (Shanghai) Tech. Co., Ltd. 2001-2025. All rights reserved.
 * Create: 2025-03-03
 */
#ifndef PCIE_BSP_RC_H
#define PCIE_BSP_RC_H
#include "pcie_bsp_plat.h"
#include <linux/pci.h>
int wing_pcie_rc_port_init(struct wing_pcie *wp, struct pci_host_bridge *bridge);
#endif
