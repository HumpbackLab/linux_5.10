/* Copyright (c) HiSilicon (Shanghai) Tech. Co., Ltd. 2001-2025. All rights reserved.
 * Create: 2025-03-03
 */

#include "asm/io.h"
#include "pcie_phy_bsp.h"
#include "pcie_bsp_plat.h"
#include "pcie_bsp_init.h"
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

static void __iomem *wing_pcie_map_bus(struct pci_bus *bus, unsigned int devfn, int where)
{
	struct pci_host_bridge *bridge = pci_find_host_bridge(bus);
	struct wing_pcie *pcie = pci_host_bridge_priv(bridge);
	int relbus;

	relbus = (bus->number << WING_PCIE_BUS_SHIFT) | (devfn << WING_PCIE_DEV_SHIFT);

	return pcie->config + relbus + where;
}

int wing_pcie_config_read(struct pci_bus *bus, unsigned int devfn, int where, int size, u32 *val)
{
	void __iomem *addr;

	addr = bus->ops->map_bus(bus, devfn, where);
	if (!addr) {
		*val = ~0;
		return PCIBIOS_DEVICE_NOT_FOUND;
	}

	return wing_pcie_read(addr, size, val);
}

int wing_pcie_config_write(struct pci_bus *bus, unsigned int devfn, int where, int size, u32 val)
{
	void __iomem *addr;

	addr = bus->ops->map_bus(bus, devfn, where);
	if (!addr)
		return PCIBIOS_DEVICE_NOT_FOUND;

	return wing_pcie_write(addr, size, val);
}

static struct pci_ops wing_pci_ops = {
	.map_bus = wing_pcie_map_bus,
	.read = wing_pcie_config_read,
	.write = wing_pcie_config_write,
};

static void wing_pcie_ap_init(const struct wing_pcie *wp)
{
	unsigned int val;
	/* Bus num set, adapting Switch */
	val = readl(wp->controller + PCIHDR_BUS_NUM);
	val &= SEC_LAT_TIMER_MASK;
	val |= PCIHDR_BUS_NUM_SET;
	writel(val, wp->controller + PCIHDR_BUS_NUM);

	/* ECAM SET */
	writel(IOB_TX_ECAM_BASE_ADDR_L, wp->controller + REG_IOB_TX_ECAM_BASE_ADDR_L);
	writel(IOB_TX_ECAM_START_BUS, wp->controller + REG_IOB_TX_ECAM_CONTROL0);
	writel(IOB_TX_ECAM_CONTROL, wp->controller + REG_IOB_TX_ECAM_CONTROL1);

	/* Write channel ID control */
	writel(IOB_RX_AML_SAME_QWID, wp->controller + REG_IOB_RX_AML_WR_CTRL);

	/* PCIe ATU config: work mode = memory */
	wing_pcie_prog_outbound_atu(wp, 0, PCIE_MEMORY_ATU, wp->port.mem_base,
				    wp->port.mem_bus_addr, wp->port.mem_size);
}

static void wing_pcie_msi_init(struct wing_pcie *wp)
{
	struct wing_pcie_port *port = &wp->port;
	void __iomem *addr = wp->controller;
	u64 msi_addr;
	u32 reg;

	port->msi_data = __get_free_pages(GFP_KERNEL, 0);
	msi_addr = virt_to_phys((void *)port->msi_data);

	/* RC Receive MSI configuration */
	wing_pcie_write(addr + REG_IOB_RX_MSI_INT_ADDR_LOW, 0x4,
			(u32)(msi_addr & 0xffffffff));
	wing_pcie_write(addr + REG_IOB_RX_MSI_INT_ADDR_HIGH, 0x4,
			(u32)((msi_addr >> 32) & 0xffffffff));

	writel(IOB_RX_MSI_INT_CTRL_ATTR, addr + REG_IOB_RX_MSI_INT_CTRL);
	reg = readl(addr + REG_IOB_RX_MSI_INT_CTRL);
	reg |= 0x1;
	writel(reg, addr + REG_IOB_RX_MSI_INT_CTRL);

	writel(PCIE_MSI_MASK, addr + REG_PCIE_MSI_MASK);
}

static void wing_pcie_intx_init(struct wing_pcie *wp)
{
	void __iomem *addr = wp->controller;

	writel(PORT_INTX_MASK, addr + REG_PORT_INTX_ASSERT_MASK);
	writel(PORT_INTX_MASK, addr + REG_PORT_INTX_DEASSERT_MASK);
}

static int wing_msi_setup_irq(struct msi_controller *chip, struct pci_dev *pdev, struct msi_desc *desc)
{
	int irq, pos;
	struct msi_msg msg;
	struct wing_pcie *wp = pdev->bus->sysdata;
	struct wing_pcie_port *port = &(wp->port);
	phys_addr_t msg_addr;

	pos = find_first_zero_bit(port->msi_irq_in_use, MAX_MSI_IRQS);
	if (pos < MAX_MSI_IRQS)
		set_bit(pos, port->msi_irq_in_use);
	else
		return -ENOSPC;

	irq = irq_create_mapping(port->msi_domain, pos);
	if (!irq)
		return -EINVAL;

	irq_set_msi_desc(irq, desc);

	msg_addr = virt_to_phys((void *)port->msi_data);

	msg.address_hi = 0;
	msg.address_lo = msg_addr;
	msg.data = pos;

	pci_write_msi_msg(irq, &msg);

	return 0;
}

static void wing_msi_teardown_irq(struct msi_controller *chip, unsigned int irq)
{
	struct irq_data *data = irq_get_irq_data(irq);
	struct msi_desc *msi = irq_data_get_msi_desc(data);
	struct wing_pcie *wp = msi_desc_to_pci_sysdata(msi);
	irq_hw_number_t hwirq = irqd_to_hwirq(data);

	if (test_bit(hwirq, wp->port.msi_irq_in_use))
		clear_bit(hwirq, wp->port.msi_irq_in_use);

	irq_dispose_mapping(irq);
}

static struct msi_controller wing_pcie_msi_chip = {
	.setup_irq = wing_msi_setup_irq,
	.teardown_irq = wing_msi_teardown_irq,
};

static void pci_msi_ack_irq(struct irq_data *d)
{
	struct msi_desc *msi = irq_data_get_msi_desc(d);
	struct wing_pcie *wp = msi_desc_to_pci_sysdata(msi);

	writel(PCIE_MSI_STATUS, wp->controller + REG_PCIE_MSI_STATUS);
}

static struct irq_chip wing_msi_irq_chip = {
	.name = "PCI-MSI",
	.irq_ack = pci_msi_ack_irq,
	.irq_enable = pci_msi_unmask_irq,
	.irq_disable = pci_msi_mask_irq,
	.irq_mask = pci_msi_mask_irq,
	.irq_unmask = pci_msi_unmask_irq,
};

static int wing_pcie_msi_map(struct irq_domain *domain, unsigned int irq, irq_hw_number_t hwirq)
{
	irq_set_chip_and_handler(irq, &wing_msi_irq_chip, handle_edge_irq);
	irq_set_chip_data(irq, domain->host_data);

	return 0;
}

static const struct irq_domain_ops msi_domain_ops = {
	.map = wing_pcie_msi_map,
};

static const struct wing_pcie_ops pcie_ops = {
	.link_up = wing_pcie_link_up,
};

int wing_pcie_perst_assert(struct wing_pcie *wp)
{
	int ret;
	u32 flags;

	if (!gpio_is_valid(wp->wp_gpio.reset_gpio))
		return -1;

	/* if low active, set gpio output low to reset pcie device */
	if (wp->wp_gpio.reset_gpio_flags == 0x1) {
		flags = GPIOF_OUT_INIT_LOW | GPIOF_ACTIVE_LOW;
	} else {
		flags = GPIOF_OUT_INIT_HIGH;
	}

	if (!wp->wp_gpio.reset_gpio_is_requested) {
		ret = devm_gpio_request(wp->dev, wp->wp_gpio.reset_gpio, "pcie-reset");
		if (ret < 0) {
			pr_err("Request reset gpio failed\n");
			return -1;
		}
		wp->wp_gpio.reset_gpio_is_requested = true;
	}

	ret = gpio_direction_output(wp->wp_gpio.reset_gpio, (flags & GPIOF_INIT_HIGH) ? 1 : 0);
	if (ret < 0) {
		pr_err("set reset gpio failed\n");
		return -1;
	}

	return ret;
}

/* deassert the PERST# signal, active the device */
int wing_pcie_perst_deassert(struct wing_pcie *wp)
{
	if (!gpio_is_valid(wp->wp_gpio.reset_gpio))
		return -1;

	/* after reset gpio, wait */
	mdelay(wp->t_seq.perst_time);

	if (wp->wp_gpio.reset_gpio_flags == 0x1) {
		/* low active, set gpio output high to release reset */
		gpio_set_value(wp->wp_gpio.reset_gpio, 0x1);
	} else {
		/* high active, set gpio output low to release reset */
		gpio_set_value(wp->wp_gpio.reset_gpio, 0x0);
	}

	return 0;
}

static int wing_pcie_host_init(struct wing_pcie *wp)
{
	wing_pcie_port_init(wp);

	wing_pcie_ap_init(wp);
	writel(0x000001, wp->controller + 0x0);

	wing_pcie_local_irq_enable(wp);

	wing_pcie_intx_init(wp);

	if (IS_ENABLED(CONFIG_PCI_MSI))
		wing_pcie_msi_init(wp);

	return 0;
}

static irqreturn_t wing_pcie_irq_msi_handler(int irq, void *data)
{
	struct wing_pcie *wp = (struct wing_pcie *)data;
	struct wing_pcie_port *port = &(wp->port);
	unsigned int tmp_irq;
	unsigned long status;
	unsigned long bit = 0;

	if (IS_ENABLED(CONFIG_PCI_MSI)) {
		status = readl(wp->controller + REG_PCIE_MSI_STATUS);
		while ((bit = find_next_bit(&status, MAX_MSI_IRQS, bit)) < MAX_MSI_IRQS) {
			tmp_irq = irq_find_mapping(port->msi_domain, bit);
			if (tmp_irq)
				generic_handle_irq(tmp_irq);
			bit++;
		}
	}

	wing_pcie_ni_irq_handler(wp);

	return bit > 0 ? IRQ_HANDLED : IRQ_NONE;
}

static int wing_pcie_setup_irq(struct wing_pcie *wp)
{
	struct device *dev = wp->dev;
	struct wing_pcie_port *port = &wp->port;
	int ret;

	wing_pcie_setup_irq_mask(wp);

	if (IS_ENABLED(CONFIG_PCI_MSI)) {
		ret = devm_request_irq(dev, wp->irq_msi, wing_pcie_irq_msi_handler, IRQF_SHARED | IRQF_NO_THREAD,
				       "pcie_msi", wp);
		if (ret) {
			dev_err(dev, "Unable to request msi irq\n");
			return ret;
		}

		/* Setup MSI */
		port->msi_domain =
			irq_domain_add_linear(dev->of_node, MAX_MSI_IRQS, &msi_domain_ops, &wing_pcie_msi_chip);
		if (!port->msi_domain) {
			dev_err(dev, "Failed to get a msi irq domain\n");
			return -1;
		}
	}

	return 0;
}

static void get_io_and_memory_ranges_from_dts(struct pci_host_bridge *bridge, struct wing_pcie_port *port)
{
	struct resource_entry *win = NULL;
	struct resource_entry *tmp = NULL;
	int ret;

	/* Get the I/O and memory ranges from DT */
	resource_list_for_each_entry_safe (win, tmp, &bridge->windows) {
		switch (resource_type(win->res)) {
		case IORESOURCE_IO:
			ret = pci_remap_iospace(win->res, port->io_base);
			if (ret != 0) {
				resource_list_destroy_entry(win);
			} else {
				port->io = win->res;
				port->io->name = "I/O";
				port->io_size = resource_size(port->io);
				port->io_bus_addr = port->io->start - win->offset;
			}
			break;
		case IORESOURCE_MEM:
			port->mem = win->res;
			port->mem->name = "MEM";
			port->mem_base = port->mem->start;
			port->mem_size = resource_size(port->mem);
			port->mem_bus_addr = port->mem->start - win->offset;
			break;
		case IORESOURCE_BUS:
			port->busn = win->res;
			break;
		}
	}
}

static void wing_pcie_fill_bridge(struct pci_host_bridge *bridge, struct wing_pcie *wp)
{
	struct device *dev = wp->dev;

	bridge->dev.parent = dev;
	bridge->sysdata = wp;
	bridge->busnr = wp->root_busn;
	bridge->ops = &wing_pci_ops;
	bridge->map_irq = of_irq_parse_and_map_pci;
	bridge->swizzle_irq = pci_common_swizzle;

	if (IS_ENABLED(CONFIG_PCI_MSI)) {
		bridge->msi = &wing_pcie_msi_chip;
		wing_pcie_msi_chip.dev = dev;
	}
}

int wing_pcie_rc_port_init(struct wing_pcie *wp, struct pci_host_bridge *bridge)
{
	int ret;
	struct wing_pcie_port *port = &wp->port;
	struct pci_bus *bus, *child;

	wp->ops = &pcie_ops;

	get_io_and_memory_ranges_from_dts(bridge, port);

	wp->root_busn = port->busn->start;

	ret = wing_pcie_setup_irq(wp);
	if (ret) {
		dev_err(wp->dev, "IRQ setup failed\n");
		return -1;
	}

#ifdef PCIE_DEBUG
	INIT_WORK(&wp->linkdown_work, wing_pcie_linkdown_work_handler);
#endif

	ret = wing_pcie_host_init(wp);
	if (ret != 0) {
		dev_err(wp->dev, "PCIe host init fail\n");
		return -1;
	}

	wing_pcie_fill_bridge(bridge, wp);

	ret = pci_scan_root_bus_bridge(bridge);
	if (ret) {
		dev_err(wp->dev, "PCIe scan bus fail\n");
		return ret;
	}

	bus = bridge->bus;

	pci_assign_unassigned_bus_resources(bus);
	list_for_each_entry (child, &bus->children, node) {
		pcie_bus_configure_settings(child);
	}

	pci_bus_add_devices(bus);

	return 0;
}
