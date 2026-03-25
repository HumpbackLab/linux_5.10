/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2024. All rights reserved.
 */

#include <linux/securec.h>
#include <linux/delay.h>
#include <linux/debugfs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/usb/ch9.h>
#include <linux/usb.h>
#include "hiusbc_core.h"
#include "hiusbc_debug.h"
#include "hiusbc_gadget.h"
#include "hiusbc_setup.h"
#include "hiusbc_debugfs.h"

#define MAX_BUF_SIZE		 32
#define HIUSBC_LOG_LEVEL_HIGHEST 0xffffffff
#define HIUSBC_LOG_LEVEL_LOWEST	 0

struct hiusbc_debugfs_log_level {
	const char *string;
	void (*cb)(void);
};

struct hiusbc_debugfs_item {
	u32 val;
	const char *string;
};

struct hiusbc_debugfs_cb {
	const char *string;
	void (*cb)(struct hiusbc *hiusbc);
};

#define dump_register_dev(nm...)                                                                                       \
	{                                                                                                              \
		.name = #nm, .offset = MPI_APP_DEVICE_REG_BASE_ADDR + nm##_OFFSET - HIUSBC_DEVICE_MODE_REG_BASE,       \
	}

#define dump_register_com(nm...)                                                                                       \
	{                                                                                                              \
		.name = #nm, .offset = MPI_APP_COM_REG_BASE_ADDR + nm##_OFFSET - HIUSBC_DEVICE_MODE_REG_BASE,          \
	}

static const struct debugfs_reg32 hiusbc_regs[] = {
	dump_register_dev(MPI_APP_DEVICE_REG_DEV_USB3_U1EL),
	dump_register_dev(MPI_APP_DEVICE_REG_DEV_USB3_U2EL),
	dump_register_dev(MPI_APP_DEVICE_REG_DEV_CFG),
	dump_register_dev(MPI_APP_DEVICE_REG_DEV_CTL),
	dump_register_dev(MPI_APP_DEVICE_REG_DEV_RST),
	dump_register_dev(MPI_APP_DEVICE_REG_DEV_STATUS),
	dump_register_dev(MPI_APP_DEVICE_REG_DEV_EVENT_EN),
	dump_register_dev(MPI_APP_DEVICE_REG_DEV_EVENT),
	dump_register_dev(MPI_APP_DEVICE_REG_DEV_U2_PORTSC),
	dump_register_dev(MPI_APP_DEVICE_REG_DEV_U3_PORTSC),
	dump_register_dev(MPI_APP_DEVICE_REG_DEV_U2PORT_TEST_MODE),
	dump_register_com(MPI_APP_COM_REG_DRD_MODE),
	dump_register_com(MPI_APP_COM_REG_CSR_RST_N),
	dump_register_com(MPI_APP_COM_REG_U3_CONTINUE_MODE),
};

static int hiusbc_log_level_show(struct seq_file *s, void *reserved)
{
	struct hiusbc *hiusbc;
	unsigned long flags;

	if (!s)
		return -1;
	hiusbc = s->private;

	spin_lock_irqsave(&hiusbc->lock, flags);
	seq_printf(s, "current log level = 0x%x\n", hiusbc_log_level);
	spin_unlock_irqrestore(&hiusbc->lock, flags);

	return 0;
}

static int hiusbc_log_level_open(struct inode *inode, struct file *file)
{
	return single_open(file, hiusbc_log_level_show, inode->i_private);
}

static void hiusbc_log_level_log_on(void)
{
	hiusbc_log_level = HIUSBC_LOG_LEVEL_HIGHEST;
	return;
}

static void hiusbc_log_level_log_off(void)
{
	hiusbc_log_level = HIUSBC_LOG_LEVEL_LOWEST;
	return;
}

static void hiusbc_log_level_err_on(void)
{
	hiusbc_log_level |= HIUSBC_DEBUG_ERR;
	return;
}

static void hiusbc_log_level_err_off(void)
{
	hiusbc_log_level &= ~HIUSBC_DEBUG_ERR;
	return;
}

static void hiusbc_log_level_sys_on(void)
{
	hiusbc_log_level |= HIUSBC_DEBUG_SYS;
	return;
}

static void hiusbc_log_level_sys_off(void)
{
	hiusbc_log_level &= ~HIUSBC_DEBUG_SYS;
	return;
}

static void hiusbc_log_level_ep_on(void)
{
	hiusbc_log_level |= HIUSBC_DEBUG_EP;
	return;
}

static void hiusbc_log_level_ep_off(void)
{
	hiusbc_log_level &= ~HIUSBC_DEBUG_EP;
	return;
}

static void hiusbc_log_level_cmd_on(void)
{
	hiusbc_log_level |= HIUSBC_DEBUG_CMD;
	return;
}

static void hiusbc_log_level_cmd_off(void)
{
	hiusbc_log_level &= ~HIUSBC_DEBUG_CMD;
	return;
}

static void hiusbc_log_level_event_on(void)
{
	hiusbc_log_level |= HIUSBC_DEBUG_EVENT;
	return;
}

static void hiusbc_log_level_event_off(void)
{
	hiusbc_log_level &= ~HIUSBC_DEBUG_EVENT;
	return;
}

static void hiusbc_log_level_xfer_on(void)
{
	hiusbc_log_level |= HIUSBC_DEBUG_XFER;
	return;
}

static void hiusbc_log_level_xfer_off(void)
{
	hiusbc_log_level &= ~HIUSBC_DEBUG_XFER;
	return;
}

static void hiusbc_log_level_ctrl_on(void)
{
	hiusbc_log_level |= HIUSBC_DEBUG_CTRL;
	return;
}

static void hiusbc_log_level_ctrl_off(void)
{
	hiusbc_log_level &= ~HIUSBC_DEBUG_CTRL;
	return;
}

static void hiusbc_log_level_isoc_on(void)
{
	hiusbc_log_level |= HIUSBC_DEBUG_ISOC;
	return;
}

static void hiusbc_log_level_isoc_off(void)
{
	hiusbc_log_level &= ~HIUSBC_DEBUG_ISOC;
	return;
}

static void hiusbc_log_level_bulk_on(void)
{
	hiusbc_log_level |= HIUSBC_DEBUG_BULK;
	return;
}

static void hiusbc_log_level_bulk_off(void)
{
	hiusbc_log_level &= ~HIUSBC_DEBUG_BULK;
	return;
}

static void hiusbc_log_level_int_on(void)
{
	hiusbc_log_level |= HIUSBC_DEBUG_INT;
	return;
}

static void hiusbc_log_level_int_off(void)
{
	hiusbc_log_level &= ~HIUSBC_DEBUG_INT;
	return;
}

static void hiusbc_log_level_temp_on(void)
{
	hiusbc_log_level |= HIUSBC_DEBUG_TEMP;
	return;
}

static void hiusbc_log_level_temp_off(void)
{
	hiusbc_log_level &= ~HIUSBC_DEBUG_TEMP;
	return;
}

static void hiusbc_log_level_evt_ring_on(void)
{
	hiusbc_log_level |= HIUSBC_DEBUG_EVT_RING;
	return;
}

static void hiusbc_log_level_evt_ring_off(void)
{
	hiusbc_log_level &= ~HIUSBC_DEBUG_EVT_RING;
	return;
}

static void hiusbc_log_level_xfer_ring_on(void)
{
	hiusbc_log_level |= HIUSBC_DEBUG_XFER_RING;
	return;
}

static void hiusbc_log_level_xfer_ring_off(void)
{
	hiusbc_log_level &= ~HIUSBC_DEBUG_XFER_RING;
	return;
}

static void hiusbc_log_level_perf_on(void)
{
	hiusbc_log_level |= HIUSBC_DEBUG_PERF;
	return;
}

static void hiusbc_log_level_perf_off(void)
{
	hiusbc_log_level &= ~HIUSBC_DEBUG_PERF;
	return;
}

static const struct hiusbc_debugfs_log_level log_level[] = {
	{ .string = "log_on", .cb = hiusbc_log_level_log_on },
	{ .string = "log_off", .cb = hiusbc_log_level_log_off },
	{ .string = "err_on", .cb = hiusbc_log_level_err_on },
	{ .string = "err_off", .cb = hiusbc_log_level_err_off },
	{ .string = "sys_on", .cb = hiusbc_log_level_sys_on },
	{ .string = "sys_off", .cb = hiusbc_log_level_sys_off },
	{ .string = "ep_on", .cb = hiusbc_log_level_ep_on },
	{ .string = "ep_off", .cb = hiusbc_log_level_ep_off },
	{ .string = "cmd_on", .cb = hiusbc_log_level_cmd_on },
	{ .string = "cmd_off", .cb = hiusbc_log_level_cmd_off },
	{ .string = "event_on", .cb = hiusbc_log_level_event_on },
	{ .string = "event_off", .cb = hiusbc_log_level_event_off },
	{ .string = "xfer_on", .cb = hiusbc_log_level_xfer_on },
	{ .string = "xfer_off", .cb = hiusbc_log_level_xfer_off },
	{ .string = "ctrl_on", .cb = hiusbc_log_level_ctrl_on },
	{ .string = "ctrl_off", .cb = hiusbc_log_level_ctrl_off },
	{ .string = "isoc_on", .cb = hiusbc_log_level_isoc_on },
	{ .string = "isoc_off", .cb = hiusbc_log_level_isoc_off },
	{ .string = "bulk_on", .cb = hiusbc_log_level_bulk_on },
	{ .string = "bulk_off", .cb = hiusbc_log_level_bulk_off },
	{ .string = "int_on", .cb = hiusbc_log_level_int_on },
	{ .string = "int_off", .cb = hiusbc_log_level_int_off },
	{ .string = "temp_on", .cb = hiusbc_log_level_temp_on },
	{ .string = "temp_off", .cb = hiusbc_log_level_temp_off },
	{ .string = "evt_ring_on", .cb = hiusbc_log_level_evt_ring_on },
	{ .string = "evt_ring_off", .cb = hiusbc_log_level_evt_ring_off },
	{ .string = "xfer_ring_on", .cb = hiusbc_log_level_xfer_ring_on },
	{ .string = "xfer_ring_off", .cb = hiusbc_log_level_xfer_ring_off },
	{ .string = "perf_on", .cb = hiusbc_log_level_perf_on },
	{ .string = "perf_off", .cb = hiusbc_log_level_perf_off }
};

static ssize_t hiusbc_log_level_write(struct file *file, const char __user *ubuf, size_t count, loff_t *ppos)
{
	u32 i;
	char buf[MAX_BUF_SIZE] = { 0 };

	if (copy_from_user(buf, ubuf, min_t(size_t, sizeof(buf) - 1, count)))
		return -EFAULT;

	for (i = 0; i < ARRAY_SIZE(log_level); i++) {
		if (!strncmp(buf, log_level[i].string, strlen(log_level[i].string))) {
			log_level[i].cb();
			break;
		}
	}
	return count;
}

static const struct file_operations hiusbc_log_level_fops = {
	.open = hiusbc_log_level_open,
	.write = hiusbc_log_level_write,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

static int hiusbc_mode_show(struct seq_file *s, void *unused)
{
	struct hiusbc *hiusbc = s->private;
	unsigned long flags;
	u32 reg;

	spin_lock_irqsave(&hiusbc->lock, flags);
	reg = hiusbc_readl(hiusbc->com_regs, MPI_APP_COM_REG_DRD_MODE_OFFSET);
	spin_unlock_irqrestore(&hiusbc->lock, flags);

	switch (hiusbc_get_drd_mode(reg)) {
	case HIUSBC_DRD_MODE_HOST:
		seq_puts(s, "host\n");
		break;
	case HIUSBC_DRD_MODE_DEVICE:
		seq_puts(s, "device\n");
		break;
	default:
		seq_printf(s, "UNKNOWN %08x\n", hiusbc_get_drd_mode(reg));
	}

	return 0;
}

static int hiusbc_mode_open(struct inode *inode, struct file *file)
{
	return single_open(file, hiusbc_mode_show, inode->i_private);
}

static ssize_t hiusbc_mode_write(struct file *file, const char __user *ubuf, size_t count, loff_t *ppos)
{
	struct seq_file *s = file->private_data;
	struct hiusbc *hiusbc = s->private;
	enum hiusbc_dr_mode mode = HIUSBC_DR_MODE_UNKNOWN;
	char buf[MAX_BUF_SIZE];

	if (copy_from_user(&buf, ubuf, min_t(size_t, sizeof(buf) - 1, count)))
		return -EFAULT;

	if (!strncmp(buf, "host", strlen("host")))
		mode = HIUSBC_DR_MODE_HOST;

	if (!strncmp(buf, "device", strlen("device")))
		mode = HIUSBC_DR_MODE_DEVICE;

	hiusbc_set_mode(hiusbc, mode);

	return count;
}

static const struct file_operations hiusbc_mode_fops = {
	.open = hiusbc_mode_open,
	.write = hiusbc_mode_write,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

static const struct hiusbc_debugfs_item testmode[] = { { .val = 0, .string = "no test\n" },
						       { .val = USB_TEST_J, .string = "test_j\n" },
						       { .val = USB_TEST_K, .string = "test_k\n" },
						       { .val = USB_TEST_SE0_NAK, .string = "test_se0_nak\n" },
						       { .val = USB_TEST_PACKET, .string = "test_packet\n" },
						       { .val = USB_TEST_FORCE_ENABLE,
							 .string = "test_force_enable\n" } };

static int hiusbc_testmode_show(struct seq_file *s, void *unused)
{
	struct hiusbc *hiusbc = s->private;
	unsigned long flags;
	u32 reg, mode, i;

	spin_lock_irqsave(&hiusbc->lock, flags);
	reg = hiusbc_readl(hiusbc->dev_regs, MPI_APP_DEVICE_REG_DEV_U2PORT_TEST_MODE_OFFSET);
	spin_unlock_irqrestore(&hiusbc->lock, flags);

	mode = hiusbc_get_u2_test_mode(reg);

	for (i = 0; i < ARRAY_SIZE(testmode); i++) {
		if (mode == testmode[i].val) {
			seq_printf(s, testmode[i].string);
			break;
		}
	}

	if (i == ARRAY_SIZE(testmode))
		seq_printf(s, "UNKNOWN %d\n", mode);

	return 0;
}

static int hiusbc_testmode_open(struct inode *inode, struct file *file)
{
	return single_open(file, hiusbc_testmode_show, inode->i_private);
}

static ssize_t hiusbc_testmode_write(struct file *file, const char __user *ubuf, size_t count, loff_t *ppos)
{
	struct seq_file *s = file->private_data;
	struct hiusbc *hiusbc = s->private;
	unsigned long flags;
	u8 mode = 0;
	char buf[MAX_BUF_SIZE];
	u32 reg, i;
	u32 remote_wakeup_backup;

	if (copy_from_user(&buf, ubuf, min_t(size_t, sizeof(buf) - 1, count)))
		return -EFAULT;

	for (i = 0; i < ARRAY_SIZE(testmode); i++) {
		if (!strncmp(buf, testmode[i].string, strlen(testmode[i].string))) {
			mode = testmode[i].val;
			break;
		}
	}

	spin_lock_irqsave(&hiusbc->lock, flags);
	reg = hiusbc_readl(hiusbc->dev_regs, MPI_APP_DEVICE_REG_DEV_CFG_OFFSET);
	reg &= ~MPI_APP_DEVICE_REG_LPM_ENABLE_MASK;
	hiusbc_writel(reg, hiusbc->dev_regs, MPI_APP_DEVICE_REG_DEV_CFG_OFFSET);

	remote_wakeup_backup = hiusbc->remote_wakeup;
	hiusbc->remote_wakeup = true;
	if (hiusbc_wakeup(hiusbc))
		hiusbc_dbg(HIUSBC_DEBUG_ERR, "failed to set link state to L0\n");
	hiusbc_req_set_test_mode(hiusbc, mode);
	hiusbc->remote_wakeup = remote_wakeup_backup;
	spin_unlock_irqrestore(&hiusbc->lock, flags);

	return count;
}

static const struct file_operations hiusbc_testmode_fops = {
	.open = hiusbc_testmode_open,
	.write = hiusbc_testmode_write,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

static const struct hiusbc_debugfs_item u2_link_state_string[] = {
	{ .val = HIUSBC_LINK_STATE_L3, .string = "L3" },
	{ .val = HIUSBC_LINK_STATE_RESET, .string = "RESET" },
	{ .val = HIUSBC_LINK_STATE_L1, .string = "L1" },
	{ .val = HIUSBC_LINK_STATE_L2, .string = "L2" },
	{ .val = HIUSBC_LINK_STATE_L0, .string = "L0" },
	{ .val = HIUSBC_LINK_STATE_TEST, .string = "TEST" },
	{ .val = HIUSBC_LINK_STATE_L1_RESUME, .string = "L1 RESUME" },
	{ .val = HIUSBC_LINK_STATE_L2_RESUME, .string = "L2 RESUME" }
};

static const struct hiusbc_debugfs_item u3_link_state_string[] = {
	{ .val = HIUSBC_LINK_STATE_U0, .string = "U0" },
	{ .val = HIUSBC_LINK_STATE_U1, .string = "U1" },
	{ .val = HIUSBC_LINK_STATE_U2, .string = "U2" },
	{ .val = HIUSBC_LINK_STATE_U3, .string = "U3" },
	{ .val = HIUSBC_LINK_STATE_ESS_DIS, .string = "eSS.Disabled" },
	{ .val = HIUSBC_LINK_STATE_RX_DET, .string = "RX.Detect" },
	{ .val = HIUSBC_LINK_STATE_ESS_INAC, .string = "eSS.Inactive" },
	{ .val = HIUSBC_LINK_STATE_POLLING, .string = "Polling" },
	{ .val = HIUSBC_LINK_STATE_RECOVERY, .string = "Recovery" },
	{ .val = HIUSBC_LINK_STATE_HOT_RESET, .string = "Hot Reset" },
	{ .val = HIUSBC_LINK_STATE_COMPLIANCE, .string = "Compliance" },
	{ .val = HIUSBC_LINK_STATE_LOOPBACK, .string = "Loopback" }
};

static const char *hiusbc_link_string(enum usb_device_speed link_speed, enum hiusbc_link_state link_state)
{
	u32 i, size;
	const struct hiusbc_debugfs_item *string = NULL;

	if (link_speed == USB_SPEED_UNKNOWN)
		return "UNKNOWN link speed\n";

	if (link_speed <= USB_SPEED_HIGH) {
		size = ARRAY_SIZE(u2_link_state_string);
		string = u2_link_state_string;
	}

	if (link_speed >= USB_SPEED_SUPER) {
		size = ARRAY_SIZE(u3_link_state_string);
		string = u3_link_state_string;
	}

	for (i = 0; i < size; i++) {
		if (link_state == string[i].val)
			return string[i].string;
	}
	return "UNKNOWN link state\n";
}

static int hiusbc_link_state_show(struct seq_file *s, void *unused)
{
	struct hiusbc *hiusbc = s->private;
	unsigned long flags;
	enum usb_device_speed speed;
	enum hiusbc_link_state state;

	spin_lock_irqsave(&hiusbc->lock, flags);
	speed = hiusbc_get_link_speed(hiusbc);
	state = hiusbc_get_link_state(hiusbc, speed);
	spin_unlock_irqrestore(&hiusbc->lock, flags);

	seq_printf(s, "%s\n", hiusbc_link_string(speed, state));

	return 0;
}

static int hiusbc_link_state_open(struct inode *inode, struct file *file)
{
	return single_open(file, hiusbc_link_state_show, inode->i_private);
}

static ssize_t hiusbc_link_state_write(struct file *file, const char __user *ubuf, size_t count, loff_t *ppos)
{
	struct seq_file *s = file->private_data;
	struct hiusbc *hiusbc = s->private;
	unsigned long flags;
	enum hiusbc_link_state state;
	enum usb_device_speed speed = USB_SPEED_SUPER;
	char buf[MAX_BUF_SIZE];

	if (copy_from_user(&buf, ubuf, min_t(size_t, sizeof(buf) - 1, count)))
		return -EFAULT;

	if (!strncmp(buf, "eSS.Disabled", strlen("eSS.Disabled"))) {
		state = HIUSBC_LINK_STATE_ESS_DIS;
	} else if (!strncmp(buf, "eSS.Inactive", strlen("eSS.Inactive"))) {
		state = HIUSBC_LINK_STATE_ESS_INAC;
	} else if (!strncmp(buf, "Recovery", strlen("Recovery"))) {
		state = HIUSBC_LINK_STATE_RECOVERY;
	} else if (!strncmp(buf, "L0", strlen("L0"))) {
		speed = USB_SPEED_HIGH;
		state = HIUSBC_LINK_STATE_L0;
	} else {
		return -EINVAL;
	}

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc_set_link_state(hiusbc, speed, state);
	spin_unlock_irqrestore(&hiusbc->lock, flags);

	return count;
}

static const struct file_operations hiusbc_link_state_fops = {
	.open = hiusbc_link_state_open,
	.write = hiusbc_link_state_write,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

static int hiusbc_maximum_speed_show(struct seq_file *s, void *reserved)
{
	struct hiusbc *hiusbc = s->private;
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	seq_printf(s,
		   "current maximum_speed %s\n"
		   "Usage:\n"
		   " write \"full\" to force USB full-speed\n"
		   " write \"high\" to force USB high-speed\n",
		   usb_speed_string(hiusbc->max_speed));
	spin_unlock_irqrestore(&hiusbc->lock, flags);

	return 0;
}

static int hiusbc_maximum_speed_open(struct inode *inode, struct file *file)
{
	return single_open(file, hiusbc_maximum_speed_show, inode->i_private);
}

static ssize_t hiusbc_maximum_speed_write(struct file *file, const char __user *ubuf, size_t count, loff_t *ppos)
{
	struct seq_file *s = file->private_data;
	struct hiusbc *hiusbc = s->private;
	unsigned long flags;
	u32 maximum_speed;
	char buf[MAX_BUF_SIZE] = { 0 };

	if (copy_from_user(buf, ubuf, min_t(size_t, sizeof(buf) - 1, count)))
		return -EFAULT;

	if (!strncmp(buf, "super+", strlen("super+")))
		maximum_speed = USB_SPEED_SUPER_PLUS;
	else if (!strncmp(buf, "super", strlen("super")))
		maximum_speed = USB_SPEED_SUPER;
	else if (!strncmp(buf, "high", strlen("high")))
		maximum_speed = USB_SPEED_HIGH;
	else if (!strncmp(buf, "full", strlen("full")))
		maximum_speed = USB_SPEED_FULL;
	else if (!strncmp(buf, "clear", strlen("clear")))
		maximum_speed = USB_SPEED_UNKNOWN;
	else
		return -EINVAL;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->max_speed = maximum_speed;
	spin_unlock_irqrestore(&hiusbc->lock, flags);

	return count;
}

static const struct file_operations hiusbc_maximum_speed_fops = {
	.open = hiusbc_maximum_speed_open,
	.write = hiusbc_maximum_speed_write,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

static int hiusbc_current_speed_show(struct seq_file *s, void *reserved)
{
	struct hiusbc *hiusbc = s->private;
	enum usb_device_speed current_speed;
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	current_speed = hiusbc_get_link_speed(hiusbc);
	seq_printf(s,
		   "current_speed %s\n"
		   "Usage:\n"
		   " write \"full\" to force USB full-speed\n"
		   " write \"high\" to force USB high-speed\n",
		   usb_speed_string(current_speed));
	spin_unlock_irqrestore(&hiusbc->lock, flags);

	return 0;
}

static int hiusbc_current_speed_open(struct inode *inode, struct file *file)
{
	return single_open(file, hiusbc_current_speed_show, inode->i_private);
}

static ssize_t hiusbc_current_speed_write(struct file *file, const char __user *ubuf, size_t count, loff_t *ppos)
{
	struct seq_file *s = file->private_data;
	struct hiusbc *hiusbc = s->private;
	unsigned long flags;
	u32 current_speed;
	char buf[MAX_BUF_SIZE] = { 0 };

	if (copy_from_user(buf, ubuf, min_t(size_t, sizeof(buf) - 1, count)))
		return -EFAULT;

	if (!strncmp(buf, "super+", strlen("super+")))
		current_speed = USB_SPEED_SUPER_PLUS;
	else if (!strncmp(buf, "super", strlen("super")))
		current_speed = USB_SPEED_SUPER;
	else if (!strncmp(buf, "high", strlen("high")))
		current_speed = USB_SPEED_HIGH;
	else if (!strncmp(buf, "full", strlen("full")))
		current_speed = USB_SPEED_FULL;
	else
		return -EINVAL;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc_set_speed(hiusbc, current_speed);
	spin_unlock_irqrestore(&hiusbc->lock, flags);

	return count;
}

static const struct file_operations hiusbc_current_speed_fops = {
	.open = hiusbc_current_speed_open,
	.write = hiusbc_current_speed_write,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

static int hiusbc_cp_test_show(struct seq_file *s, void *reserved)
{
	struct hiusbc *hiusbc = s->private;
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	seq_printf(s, "[cptest mode: %u]\n", hiusbc->cp_test);
	spin_unlock_irqrestore(&hiusbc->lock, flags);

	return 0;
}

static int hiusbc_cp_test_open(struct inode *inode, struct file *file)
{
	return single_open(file, hiusbc_cp_test_show, inode->i_private);
}

static ssize_t hiusbc_cp_test_write(struct file *file, const char __user *ubuf, size_t count, loff_t *ppos)
{
	struct seq_file *s = file->private_data;
	struct hiusbc *hiusbc = s->private;
	unsigned long flags;
	char buf[MAX_BUF_SIZE] = { 0 };

	if (copy_from_user(buf, ubuf, min_t(size_t, sizeof(buf) - 1, count)))
		return -EFAULT;

	if (!strncmp(buf, "cp0", strlen("cp0"))) {
		spin_lock_irqsave(&hiusbc->lock, flags);
		hiusbc_cptest_set_to_cp0(hiusbc);
		spin_unlock_irqrestore(&hiusbc->lock, flags);
		return count;
	}

	if (!strncmp(buf, "next_pattern", strlen("next_pattern"))) {
		spin_lock_irqsave(&hiusbc->lock, flags);
		hiusbc_cptest_next_pattern(hiusbc);
		spin_unlock_irqrestore(&hiusbc->lock, flags);
		return count;
	}

	return -EINVAL;
}

static const struct file_operations hiusbc_cp_test_fops = {
	.open = hiusbc_cp_test_open,
	.write = hiusbc_cp_test_write,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

static int hiusbc_lpm_show(struct seq_file *s, void *reserved)
{
	struct hiusbc *hiusbc = s->private;
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	seq_printf(s,
		   "u2 host lpm is %s\n"
		   "u2 device lpm is %s\n"
		   "u3 host lpm is %s\n"
		   "u3 device lpm is %s\n"
		   "u3 device lpm u1 accept is %s\n"
		   "u3 device lpm u2 accept is %s\n"
		   "u3 device lpm u1 initiate is %s\n"
		   "u3 device lpm u2 initiate is %s\n",
		   hiusbc->usb2_host_lpm_capable ? "on" : "off", hiusbc->usb2_dev_lpm_capable ? "on" : "off",
		   hiusbc->usb3_host_lpm_capable ? "on" : "off", hiusbc->usb3_dev_lpm_capable ? "on" : "off",
		   hiusbc->usb3_dev_lpm_u1_accept ? "on" : "off", hiusbc->usb3_dev_lpm_u2_accept ? "on" : "off",
		   hiusbc->usb3_dev_lpm_u1_initiate ? "on" : "off", hiusbc->usb3_dev_lpm_u2_initiate ? "on" : "off");
	spin_unlock_irqrestore(&hiusbc->lock, flags);

	return 0;
}

static int hiusbc_lpm_open(struct inode *inode, struct file *file)
{
	return single_open(file, hiusbc_lpm_show, inode->i_private);
}

static void usb2_host_lpm_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb2_host_lpm_capable = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb2_host_lpm_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb2_host_lpm_capable = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb2_device_lpm_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb2_dev_lpm_capable = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb2_device_lpm_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb2_dev_lpm_capable = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_host_lpm_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb3_host_lpm_capable = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_host_lpm_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb3_host_lpm_capable = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_device_lpm_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb3_dev_lpm_capable = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_device_lpm_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb3_dev_lpm_capable = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_u1_accept_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb3_dev_lpm_u1_accept = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_u1_accept_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb3_dev_lpm_u1_accept = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_u2_accept_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb3_dev_lpm_u2_accept = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_u2_accept_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb3_dev_lpm_u2_accept = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_u1_init_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb3_dev_lpm_u1_initiate = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_u1_init_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb3_dev_lpm_u1_initiate = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_u2_init_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb3_dev_lpm_u2_initiate = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_u2_init_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb3_dev_lpm_u2_initiate = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_ux_exit_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb3_dev_lpm_ux_exit = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_ux_exit_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->usb3_dev_lpm_ux_exit = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static const struct hiusbc_debugfs_cb lpm_option[] = { { .string = "usb2_host_on", .cb = usb2_host_lpm_on },
						       { .string = "usb2_host_off", .cb = usb2_host_lpm_off },
						       { .string = "usb2_device_on", .cb = usb2_device_lpm_on },
						       { .string = "usb2_device_off", .cb = usb2_device_lpm_off },
						       { .string = "usb3_host_on", .cb = usb3_host_lpm_on },
						       { .string = "usb3_host_off", .cb = usb3_host_lpm_off },
						       { .string = "usb3_device_on", .cb = usb3_device_lpm_on },
						       { .string = "usb3_device_off", .cb = usb3_device_lpm_off },
						       { .string = "u1_accept_on", .cb = usb3_u1_accept_on },
						       { .string = "u1_accept_off", .cb = usb3_u1_accept_off },
						       { .string = "u2_accept_on", .cb = usb3_u2_accept_on },
						       { .string = "u2_accept_off", .cb = usb3_u2_accept_off },
						       { .string = "u1_init_on", .cb = usb3_u1_init_on },
						       { .string = "u1_init_off", .cb = usb3_u1_init_off },
						       { .string = "u2_init_on", .cb = usb3_u2_init_on },
						       { .string = "u2_init_off", .cb = usb3_u2_init_off },
						       { .string = "ux_exit_on", .cb = usb3_ux_exit_on },
						       { .string = "ux_exit_off", .cb = usb3_ux_exit_off } };

static ssize_t hiusbc_lpm_write(struct file *file, const char __user *ubuf, size_t count, loff_t *ppos)
{
	struct seq_file *s = file->private_data;
	struct hiusbc *hiusbc = s->private;
	char buf[MAX_BUF_SIZE] = { 0 };
	u32 i;

	if (copy_from_user(buf, ubuf, min_t(size_t, sizeof(buf) - 1, count)))
		return -EFAULT;

	for (i = 0; i < ARRAY_SIZE(lpm_option); i++) {
		if (!strncmp(buf, lpm_option[i].string, strlen(lpm_option[i].string))) {
			lpm_option[i].cb(hiusbc);
			return count;
		}
	}

	return -EINVAL;
}

static const struct file_operations hiusbc_lpm_fops = {
	.open = hiusbc_lpm_open,
	.write = hiusbc_lpm_write,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

static int hiusbc_fpga_debug_show(struct seq_file *s, void *reserved)
{
	struct hiusbc *hiusbc = s->private;
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	seq_printf(s, "db_on_received_event is %s\n", hiusbc->db_on_received_event ? "on" : "off");
	spin_unlock_irqrestore(&hiusbc->lock, flags);

	return 0;
}

static int hiusbc_fpga_debug_open(struct inode *inode, struct file *file)
{
	return single_open(file, hiusbc_fpga_debug_show, inode->i_private);
}

static const struct hiusbc_debugfs_item eps_info[] = { { .val = 0, .string = "ep0" }, { .val = 1, .string = "ep1" },
						       { .val = 2, .string = "ep2" }, { .val = 3, .string = "ep3" },
						       { .val = 4, .string = "ep4" }, { .val = 5, .string = "ep5" },
						       { .val = 6, .string = "ep6" }, { .val = 7, .string = "ep7" },
						       { .val = 8, .string = "ep8" }, { .val = 9, .string = "ep9" } };

static const struct hiusbc_debugfs_item knock_eps_info[] = {
	{ .val = 2, .string = "knock_ep2" },   { .val = 3, .string = "knock_ep3" },
	{ .val = 4, .string = "knock_ep4" },   { .val = 5, .string = "knock_ep5" },
	{ .val = 6, .string = "knock_ep6" },   { .val = 7, .string = "knock_ep7" },
	{ .val = 8, .string = "knock_ep8" },   { .val = 9, .string = "knock_ep9" },
	{ .val = 10, .string = "knock_ep10" }, { .val = 11, .string = "knock_ep11" },
	{ .val = 12, .string = "knock_ep12" }, { .val = 13, .string = "knock_ep13" },
	{ .val = 14, .string = "knock_ep14" }, { .val = 15, .string = "knock_ep15" },
	{ .val = 16, .string = "knock_ep16" }
};

static const struct hiusbc_debugfs_item force_maxp[] = { { .val = 4, .string = "quarter_maxp" },
							 { .val = 2, .string = "half_maxp" },
							 { .val = 1, .string = "normal_maxp" } };

static void usb3_more_db(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->db_on_received_event = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_less_db(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->db_on_received_event = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_trpu_reset_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->trpu_reset_switch = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_trpu_reset_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->trpu_reset_switch = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_stop_switch_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->stop_before_drd_switch = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_stop_switch_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->stop_before_drd_switch = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_reset_switch_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->reset_before_drd_switch = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_reset_switch_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->reset_before_drd_switch = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void usb3_dev_event(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc_show_dev_event_counter(hiusbc);
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void disconnect_in_suspend_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->disconnect_in_suspend = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void disconnect_in_suspend_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->disconnect_in_suspend = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void ltssm_dump_on(struct hiusbc *hiusbc)
{
	unsigned long flags;
	u32 reg;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->ltssm_dump = 1;

	reg = hiusbc_readl(hiusbc->u3_link_regs, MPI_U3_LINK_REG_CSR_DFX_STATE_CFG_OFFSET);
	reg |= MPI_U3_LINK_REG_CSR_DFX_STATE_WR_EN_MASK;
	hiusbc_writel(reg, hiusbc->u3_link_regs, MPI_U3_LINK_REG_CSR_DFX_STATE_CFG_OFFSET);

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void ltssm_dump_off(struct hiusbc *hiusbc)
{
	unsigned long flags;
	u32 reg;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->ltssm_dump = 0;

	reg = hiusbc_readl(hiusbc->u3_link_regs, MPI_U3_LINK_REG_CSR_DFX_STATE_CFG_OFFSET);
	reg &= ~MPI_U3_LINK_REG_CSR_DFX_STATE_WR_EN_MASK;
	hiusbc_writel(reg, hiusbc->u3_link_regs, MPI_U3_LINK_REG_CSR_DFX_STATE_CFG_OFFSET);

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void ltssm_dump_clear(struct hiusbc *hiusbc)
{
	unsigned long flags;
	u32 reg_dfx;

	spin_lock_irqsave(&hiusbc->lock, flags);
	reg_dfx = hiusbc_readl(hiusbc->u3_link_regs, MPI_U3_LINK_REG_CSR_DFX_STATE_CFG_OFFSET);
	reg_dfx |= MPI_U3_LINK_REG_CSR_DFX_STATE_CLR_MASK;
	hiusbc_writel(reg_dfx, hiusbc->u3_link_regs, MPI_U3_LINK_REG_CSR_DFX_STATE_CFG_OFFSET);

	udelay(10);

	reg_dfx &= ~MPI_U3_LINK_REG_CSR_DFX_STATE_CLR_MASK;
	hiusbc_writel(reg_dfx, hiusbc->u3_link_regs, MPI_U3_LINK_REG_CSR_DFX_STATE_CFG_OFFSET);

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void sg_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->sg_supported = 1;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void sg_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	hiusbc->sg_supported = 0;
	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

const char *ltssm_state_string[78] = { "EDD_INIT",
				       "EDD_RST",
				       "EDD_PWC",
				       "EDD_MAIN",
				       "EDD_DEFAULT",
				       "EDD_ERROR",
				       "EI_PWC",
				       "EI_QUIET",
				       "EI_DIS_DET",
				       "RXD_INIT",
				       "RXD_PWC0",
				       "RXD_RST",
				       "RXD_WR0",
				       "RXD_PWC1",
				       "RXD_WR1",
				       "RXD_PWC2",
				       "RXD_ACTIVE",
				       "RXD_QUIET",
				       "POLL_PWC",
				       "POLL_LFPS",
				       "POLL_LPFSP",
				       "POLL_PM",
				       "POLL_RATEC",
				       "POLL_PC",
				       "POLL_RXEQ",
				       "POLL_ACTIVE",
				       "POLL_CONFIG",
				       "POLL_IDLE",
				       "RECOV_ACTIVE",
				       "RECOV_CONFIG",
				       "RECOV_IDLE",
				       "HR_ACTIVE",
				       "HR_EXIT",
				       "CP_RATE",
				       "CP_NORMAL",
				       "LPBK_M",
				       "LPBK_S",
				       "LPBK_EXIT_IV_STAGE1",
				       "LPBK_EXIT_IV_STAGE2",
				       "LPBK_EXIT_PV",
				       "U0",
				       "U1_ENTRY_PWC",
				       "U1_MAIN",
				       "U1_WAIT_PV",
				       "U1_EXIT_PWC0",
				       "U1_EXIT_PWC1",
				       "U1_EXIT_IV_STAGE1",
				       "U1_EXIT_IV_STAGE2",
				       "U1_EXIT_PV",
				       "U2_ENTRY_PWC",
				       "U2_MAIN",
				       "U2_RXD",
				       "U2_WAIT_PV",
				       "U2_EXIT_PWC0",
				       "U2_EXIT_PV",
				       "U2_EXIT_PWC1",
				       "U2_EXIT_IV_STAGE1",
				       "U2_EXIT_IV_STAGE2",
				       "U3_ENTRY_PWC",
				       "U3_MAIN",
				       "U3_RXD",
				       "U3_WAIT_PV",
				       "U3_EXIT_PWC0",
				       "U3_EXIT_PV",
				       "U3_EXIT_PWC1",
				       "U3_EXIT_IV_STAGE1",
				       "U3_EXIT_IV_STAGE2",
				       "U3_FAIL_PWC",
				       "RECOV_RXD_TMP",
				       "RXD_WAIT_PHY_READY",
				       "RXD_PWR_CHG",
				       "RXD_RATE_CHG",
				       "LPBK_PWR_CHG",
				       "LPBK_RATE_CHG",
				       "FAKE_U0",
				       "EDD_RXD_P3",
				       "EDD_RXD_P2",
				       "POLL_LPFS_RATEC" };

static void ltssm_dump_show(struct hiusbc *hiusbc)
{
	unsigned long flags;
	u32 ltssm_dump[33] = { 0 };
	u64 ltssm_tmp = 0;
	u8 state[155] = { 0 };
	int index = 0;
	u8 count = 0;
	u8 print_index = 0;

	spin_lock_irqsave(&hiusbc->lock, flags);

	pr_err("start dump ltssm:\n");
	for (index = 0; index <= 32; index++)
		ltssm_dump[index] =
			hiusbc_readl(hiusbc->u3_link_regs, MPI_U3_LINK_REG_CSR_STATE_DFX_REG0_OFFSET + index * 4);

	for (index = 32; index > 0; index -= 4) {
		pr_err("0x%x, 0x%x, 0x%x, 0x%x, \n", ltssm_dump[index], ltssm_dump[index - 1], ltssm_dump[index - 2],
		       ltssm_dump[index - 3]);

		if (index == 4)
			pr_err("0x%x\n", ltssm_dump[index - 4]);
	}

	for (index = 32; index >= 0; index -= 2) {
		if (count == 0)
			ltssm_tmp = ((u64)ltssm_dump[index] << (32 - count)) | (ltssm_dump[index - 1] >> count);
		else if (count == 16)
			ltssm_tmp =
				((u64)ltssm_dump[index + 1] << (64 - count)) | ((u64)ltssm_dump[index] << (32 - count));
		else
			ltssm_tmp = ((u64)ltssm_dump[index + 1] << (64 - count)) |
				    ((u64)ltssm_dump[index] << (32 - count)) | (ltssm_dump[index - 1] >> count);

		for (print_index = 1; print_index <= 9; print_index++)
			state[count * 9 + print_index - 1] = (u8)(ltssm_tmp >> (64 - (print_index * 7))) & 0x7f;
		count++;
	}

	pr_err("show ltssm:\n");
	for (index = 0; index < 150; index += 3)
		pr_err("%u.%s << %u.%s << %u.%s <<\n", state[index], ltssm_state_string[state[index]], state[index + 1],
		       ltssm_state_string[state[index + 1]], state[index + 2], ltssm_state_string[state[index + 2]]);

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static const struct hiusbc_debugfs_cb fpga_debug_option[] = {
	{ .string = "more_db", .cb = usb3_more_db },
	{ .string = "less_db", .cb = usb3_less_db },
	{ .string = "trpu_reset_on", .cb = usb3_trpu_reset_on },
	{ .string = "trpu_reset_off", .cb = usb3_trpu_reset_off },
	{ .string = "stop_switch_on", .cb = usb3_stop_switch_on },
	{ .string = "stop_switch_off", .cb = usb3_stop_switch_off },
	{ .string = "reset_switch_on", .cb = usb3_reset_switch_on },
	{ .string = "reset_switch_off", .cb = usb3_reset_switch_off },
	{ .string = "dev_event", .cb = usb3_dev_event },
	{ .string = "disc_in_sus_on", .cb = disconnect_in_suspend_on },
	{ .string = "disc_in_sus_off", .cb = disconnect_in_suspend_off },
	{ .string = "ltssm_dump_on", .cb = ltssm_dump_on },
	{ .string = "ltssm_dump_off", .cb = ltssm_dump_off },
	{ .string = "ltssm_dump_clr", .cb = ltssm_dump_clear },
	{ .string = "ltssm_dump_show", .cb = ltssm_dump_show },
	{ .string = "sg_on", .cb = sg_on },
	{ .string = "sg_off", .cb = sg_off },
};

static ssize_t hiusbc_fpga_debug_write(struct file *file, const char __user *ubuf, size_t count, loff_t *ppos)
{
	struct seq_file *s = file->private_data;
	struct hiusbc *hiusbc = s->private;
	u32 i;
	char buf[MAX_BUF_SIZE] = { 0 };

	if (copy_from_user(buf, ubuf, min_t(size_t, sizeof(buf) - 1, count)))
		return -EFAULT;

	for (i = 0; i < ARRAY_SIZE(fpga_debug_option); i++) {
		if (!strncmp(buf, fpga_debug_option[i].string, strlen(fpga_debug_option[i].string))) {
			fpga_debug_option[i].cb(hiusbc);
			return count;
		}
	}

	for (i = 0; i < ARRAY_SIZE(eps_info); i++) {
		if (!strncmp(buf, eps_info[i].string, strlen(eps_info[i].string))) {
			hiusbc_show_xfer_event_counter(hiusbc->eps[eps_info[i].val]);
			return count;
		}
	}

	for (i = 0; i < ARRAY_SIZE(knock_eps_info); i++) {
		if (!strncmp(buf, knock_eps_info[i].string, strlen(knock_eps_info[i].string))) {
			hiusbc_debug_knock_ep(hiusbc->eps[knock_eps_info[i].val]);
			return count;
		}
	}

#ifdef CONFIG_HIUSBC_EDA_TEST_CASE
	for (i = 0; i < ARRAY_SIZE(force_maxp); i++) {
		if (!strncmp(buf, force_maxp[i].string, strlen(force_maxp[i].string))) {
			hiusbc->force_maxp = force_maxp[i].val;
			return count;
		}
	}
#endif
	return -EINVAL;
}

static const struct file_operations hiusbc_fpga_debug_fops = {
	.open = hiusbc_fpga_debug_open,
	.write = hiusbc_fpga_debug_write,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

static atomic_t hiusbc_noc_err_flag = ATOMIC_INIT(0);
static u64 hiusbc_noc_err_addr;

static ssize_t hiusbc_noc_err_write(struct file *file, const char __user *ubuf, size_t count, loff_t *ppos)
{
	char buf[32] = { 0 };

	if (!ubuf)
		return -EFAULT;

	if (copy_from_user(buf, ubuf, min_t(size_t, sizeof(buf) - 1, count)))
		return -EFAULT;

	if (sscanf_s(buf, "0x%llx", &hiusbc_noc_err_addr) != 1) {
		pr_err("inject addr illegal !\n");
		return -EFAULT;
	}

	pr_err("%s: 0x%llx\n", __func__, hiusbc_noc_err_addr);
	atomic_set(&hiusbc_noc_err_flag, 1);

	return count;
}

static int hiusbc_noc_err_show(struct seq_file *s, void *reserved)
{
	seq_printf(s, "[noc activity test mode: %d]\n", atomic_read(&hiusbc_noc_err_flag));
	return 0;
}

static int hiusbc_noc_err_open(struct inode *inode, struct file *file)
{
	return single_open(file, hiusbc_noc_err_show, inode->i_private);
}

int hiusbc_is_test_noc_err(void)
{
	return atomic_read(&hiusbc_noc_err_flag);
}

u64 hiusbc_get_noc_err_addr(u64 addr)
{
	if (!addr)
		pr_err("[USB.NOC.TEST] get input addr:0x%llx\n", addr);

	return hiusbc_noc_err_addr;
}

static const struct file_operations hiusbc_noc_err_fops = {
	.open = hiusbc_noc_err_open,
	.write = hiusbc_noc_err_write,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

static int hiusbc_phy_show(struct seq_file *s, void *reserved)
{
	struct hiusbc *hiusbc = s->private;
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);
	seq_printf(s, "TBD: Print top ctrl regs\n");
	spin_unlock_irqrestore(&hiusbc->lock, flags);

	return 0;
}

static int hiusbc_phy_open(struct inode *inode, struct file *file)
{
	return single_open(file, hiusbc_phy_show, inode->i_private);
}

static void check_phy_clk_lock_rt(struct hiusbc *hiusbc)
{
	unsigned long flags;
	u32 reg;

	spin_lock_irqsave(&hiusbc->lock, flags);

	/* read result */
	reg = hiusbc_readl(hiusbc->hub_regs, USBC_HUB_REG_CUR_LOC_STATUS_OFFSET);
	/* show u2 phy clk result */
	if (reg & USBC_HUB_REG_CUR_CLK_U2PHY_LOC_MASK)
		pr_err("u2 phy clk NG!\n");
	else
		pr_err("u2 phy clk OK!\n");

	/* show u3 phy clk result */
	if (reg & USBC_HUB_REG_CUR_CLK_PIPE_LOC_MASK)
		pr_err("u3 phy clk NG!\n");
	else
		pr_err("u3 phy clk OK!\n");

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void check_phy_clk_freq(struct hiusbc *hiusbc)
{
	unsigned long flags;
	u32 reg;
	u8 u2_done = 0;
	u8 u3_done = 0;
	u32 timeout = 1000;
	u64 clk_pipe_freq_exam_counter, clk_u2phy_freq_exam_counter;
	u64 clk_pipe_freq, clk_u2phy_freq;
	u64 result;

	spin_lock_irqsave(&hiusbc->lock, flags);

	/* enable phy clk freq exam */
	reg = hiusbc_readl(hiusbc->hub_regs, USBC_HUB_REG_FREQ_EXAM_EN_OFFSET);
	reg &= ~USBC_HUB_REG_CLK_U2PHY_EXAM_EN_MASK;
	reg &= ~USBC_HUB_REG_CLK_PIPE_EXAM_EN_MASK;
	hiusbc_writel(reg, hiusbc->hub_regs, USBC_HUB_REG_FREQ_EXAM_EN_OFFSET);

	reg = hiusbc_readl(hiusbc->hub_regs, USBC_HUB_REG_FREQ_EXAM_EN_OFFSET);
	reg |= USBC_HUB_REG_CLK_U2PHY_EXAM_EN_MASK;
	reg |= USBC_HUB_REG_CLK_PIPE_EXAM_EN_MASK;
	hiusbc_writel(reg, hiusbc->hub_regs, USBC_HUB_REG_FREQ_EXAM_EN_OFFSET);

	do {
		reg = hiusbc_readl(hiusbc->hub_regs, USBC_HUB_REG_FREQ_EXAM_DONE_OFFSET);
		if (reg & USBC_HUB_REG_CLK_U2PHY_FREQ_EXAM_DONE_MASK)
			u2_done = 1;

		if (reg & USBC_HUB_REG_CLK_PIPE_FREQ_EXAM_DONE_MASK)
			u3_done = 1;

		udelay(1);
	} while (!(u2_done && u3_done) && --timeout);

	/* show phy clk freq result */
	reg = hiusbc_readl(hiusbc->hub_regs, USBC_HUB_REG_FREQ_EXAM_COUNTER_OFFSET);
	if (u2_done) {
		clk_u2phy_freq_exam_counter = (u64)(reg & USBC_HUB_REG_CLK_U2PHY_FREQ_EXAM_COUNTER_MASK) * 232000;
		do_div(clk_u2phy_freq_exam_counter, 0x400);

		clk_u2phy_freq = result * 77;
		do_div(clk_u2phy_freq, 232);
		pr_err("u2 phy clk freq = %lld or %lld KHz.\n", clk_u2phy_freq_exam_counter, clk_u2phy_freq);
	} else {
		pr_err("u2 phy clk freq timeout!!!\n");
	}

	if (u3_done) {
		clk_pipe_freq_exam_counter = (u64)((reg & USBC_HUB_REG_CLK_PIPE_FREQ_EXAM_COUNTER_MASK) >>
				USBC_HUB_REG_CLK_PIPE_FREQ_EXAM_COUNTER_SHIFT) * 232000;
		do_div(clk_pipe_freq_exam_counter, 0x400);

		clk_pipe_freq = result * 77;
		do_div(clk_pipe_freq, 232);
		pr_err("u3 phy clk freq = %lld or %lld KHz/\n", clk_pipe_freq_exam_counter, clk_pipe_freq);
	} else {
		pr_err("u3 phy clk freq timeout!!!\n");
	}

	// disable phy clk freq exam.
	reg = hiusbc_readl(hiusbc->hub_regs, USBC_HUB_REG_FREQ_EXAM_EN_OFFSET);
	reg &= ~USBC_HUB_REG_CLK_U2PHY_EXAM_EN_MASK;
	reg &= ~USBC_HUB_REG_CLK_PIPE_EXAM_EN_MASK;
	hiusbc_writel(reg, hiusbc->hub_regs, USBC_HUB_REG_FREQ_EXAM_EN_OFFSET);

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void set_phy_sel_mode(struct hiusbc *hiusbc, u32 value)
{
	u32 reg;

	reg = hiusbc_readl(hiusbc->com_regs, MPI_APP_COM_REG_PHY_SEL_MODE_OFFSET);
	reg &= ~MPI_APP_COM_REG_PHY_SEL_MODE_MASK;
	reg |= hiusbc_phy_set(value);
	hiusbc_writel(reg, hiusbc->com_regs, MPI_APP_COM_REG_PHY_SEL_MODE_OFFSET);

	reg = hiusbc_readl(hiusbc->com_regs, MPI_APP_COM_REG_U3_CONTINUE_MODE_OFFSET);
	if (value == HIUSBC_PHY_SET_U2_ONLY) {
		reg |= MPI_APP_COM_REG_USBC_U2_EN_MASK;
		reg &= ~MPI_APP_COM_REG_USBC_U3_EN_MASK;
	} else if (value == HIUSBC_PHY_SET_U3_ONLY) {
		reg &= ~MPI_APP_COM_REG_USBC_U2_EN_MASK;
		reg |= MPI_APP_COM_REG_USBC_U3_EN_MASK;
	} else {
		reg |= MPI_APP_COM_REG_USBC_U2_EN_MASK;
		reg |= MPI_APP_COM_REG_USBC_U3_EN_MASK;
	}
	if (value == HIUSBC_PHY_SET_U3_ONLY) {
		// if u3 link fail, not switch to u2.
		reg |= MPI_APP_COM_REG_U3_CONTINUE_MODE_MASK;
	} else {
		// if u3 link fail, switch to u2.
		reg &= ~MPI_APP_COM_REG_U3_CONTINUE_MODE_MASK;
	}
	hiusbc_writel(reg, hiusbc->com_regs, MPI_APP_COM_REG_U3_CONTINUE_MODE_OFFSET);
}

static void set_phy_u2only(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);

	/* only turn on U2 phy. */
	set_phy_sel_mode(hiusbc, HIUSBC_PHY_SET_U2_ONLY);

	pr_err("DONE!\n");

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void set_phy_u3only(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);

	/* only turn on U3 phy. */
	set_phy_sel_mode(hiusbc, HIUSBC_PHY_SET_U3_ONLY);

	pr_err("DONE!\n");

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void set_phy_u2u3(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);

	/* only turn on U2 and U3 phy. */
	set_phy_sel_mode(hiusbc, HIUSBC_PHY_SET_BOTH);

	pr_err("DONE!\n");

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void set_vbus_sel_mode(struct hiusbc *hiusbc, u32 value)
{
	u32 reg;

	reg = hiusbc_readl(hiusbc->com_regs, MPI_APP_COM_REG_VBUS_SEL_MODE_OFFSET);
	reg &= ~MPI_APP_COM_REG_VBUS_SEL_MODE_MASK;
	reg |= hiusbc_vbus_sel_mode(value);
	hiusbc_writel(reg, hiusbc->com_regs, MPI_APP_COM_REG_VBUS_SEL_MODE_OFFSET);
}

static void set_u2_vbus_sel(struct hiusbc *hiusbc, u32 value)
{
	u32 reg;

	reg = hiusbc_readl(hiusbc->com_regs, MPI_APP_COM_REG_U2_VBUS_SEL_OFFSET);
	reg &= ~MPI_APP_COM_REG_U2_VBUS_SEL_MASK;
	reg |= hiusbc_u2_vbus_sel(value);
	hiusbc_writel(reg, hiusbc->com_regs, MPI_APP_COM_REG_U2_VBUS_SEL_OFFSET);
}

static void set_u3_vbus_sel(struct hiusbc *hiusbc, u32 value)
{
	u32 reg;

	reg = hiusbc_readl(hiusbc->com_regs, MPI_APP_COM_REG_U3_VBUS_SEL_OFFSET);
	reg &= ~MPI_APP_COM_REG_U3_VBUS_SEL_MASK;
	reg |= hiusbc_u3_vbus_sel(value);
	hiusbc_writel(reg, hiusbc->com_regs, MPI_APP_COM_REG_U3_VBUS_SEL_OFFSET);
}

static void set_u2_vbus_force_value(struct hiusbc *hiusbc, u32 value)
{
	u32 reg;

	reg = hiusbc_readl(hiusbc->com_regs, MPI_APP_COM_REG_U2_VBUS_FCE_EN_OFFSET);
	if (value) {
		reg |= MPI_APP_COM_REG_U2_VBUS_FCE_EN_MASK;
	} else {
		reg &= ~MPI_APP_COM_REG_U2_VBUS_FCE_EN_MASK;
	}
	hiusbc_writel(reg, hiusbc->com_regs, MPI_APP_COM_REG_U2_VBUS_FCE_EN_OFFSET);
}

static void set_u3_vbus_force_value(struct hiusbc *hiusbc, u32 value)
{
	u32 reg;

	reg = hiusbc_readl(hiusbc->com_regs, MPI_APP_COM_REG_U3_VBUS_FCE_EN_OFFSET);
	if (value) {
		reg |= MPI_APP_COM_REG_U3_VBUS_FCE_EN_MASK;
	} else {
		reg &= ~MPI_APP_COM_REG_U3_VBUS_FCE_EN_MASK;
	}
	hiusbc_writel(reg, hiusbc->com_regs, MPI_APP_COM_REG_U3_VBUS_FCE_EN_OFFSET);
}

static void set_vbus_from_soc(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);

	set_vbus_sel_mode(hiusbc, HIUSBC_VBUS_U2);
	set_u2_vbus_sel(hiusbc, HIUSBC_U2_VBUS_FROM_SOC);

	pr_err("DONE!\n");

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void set_vbus_from_u2phy(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);

	set_vbus_sel_mode(hiusbc, HIUSBC_VBUS_U2);
	set_u2_vbus_sel(hiusbc, HIUSBC_U2_VBUS_FROM_ULPI);

	pr_err("DONE!\n");

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void set_vbus_from_u2force_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);

	set_vbus_sel_mode(hiusbc, HIUSBC_VBUS_U2);
	set_u2_vbus_sel(hiusbc, HIUSBC_U2_VBUS_FORCE);
	set_u2_vbus_force_value(hiusbc, 1);

	pr_err("DONE!\n");

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void set_vbus_from_u2force_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);

	set_vbus_sel_mode(hiusbc, HIUSBC_VBUS_U2);
	set_u2_vbus_sel(hiusbc, HIUSBC_U2_VBUS_FORCE);
	set_u2_vbus_force_value(hiusbc, 0);

	pr_err("DONE!\n");

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void set_vbus_from_u3phy(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);

	set_vbus_sel_mode(hiusbc, HIUSBC_VBUS_U3);
	set_u3_vbus_sel(hiusbc, HIUSBC_U3_VBUS_FROM_PIPE);

	pr_err("DONE!\n");

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void set_vbus_from_u3force_on(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);

	set_vbus_sel_mode(hiusbc, HIUSBC_VBUS_U3);
	set_u3_vbus_sel(hiusbc, HIUSBC_U3_VBUS_FORCE);
	set_u3_vbus_force_value(hiusbc, 1);

	pr_err("DONE!\n");

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static void set_vbus_from_u3force_off(struct hiusbc *hiusbc)
{
	unsigned long flags;

	spin_lock_irqsave(&hiusbc->lock, flags);

	set_vbus_sel_mode(hiusbc, HIUSBC_VBUS_U3);
	set_u3_vbus_sel(hiusbc, HIUSBC_U3_VBUS_FORCE);
	set_u3_vbus_force_value(hiusbc, 0);

	pr_err("DONE!\n");

	spin_unlock_irqrestore(&hiusbc->lock, flags);
}

static const struct hiusbc_debugfs_cb phy_option[] = {
	{ .string = "clk_lock", .cb = check_phy_clk_lock_rt },
	{ .string = "clk_freq", .cb = check_phy_clk_freq },
	{ .string = "mode_u2only", .cb = set_phy_u2only },
	{ .string = "mode_u3only", .cb = set_phy_u3only },
	{ .string = "mode_u2u3", .cb = set_phy_u2u3 },
	{ .string = "vbus_soc", .cb = set_vbus_from_soc },
	{ .string = "vbus_u2phy", .cb = set_vbus_from_u2phy },
	{ .string = "vbus_u2force_on", .cb = set_vbus_from_u2force_on },
	{ .string = "vbus_u2force_off", .cb = set_vbus_from_u2force_off },
	{ .string = "vbus_u3phy", .cb = set_vbus_from_u3phy },
	{ .string = "vbus_u3force_on", .cb = set_vbus_from_u3force_on },
	{ .string = "vbus_u3force_off", .cb = set_vbus_from_u3force_off },
};

static ssize_t hiusbc_phy_write(struct file *file, const char __user *ubuf, size_t count, loff_t *ppos)
{
	struct seq_file *s = file->private_data;
	struct hiusbc *hiusbc = s->private;
	u32 i;
	char buf[MAX_BUF_SIZE] = { 0 };

	if (copy_from_user(buf, ubuf, min_t(size_t, sizeof(buf) - 1, count)))
		return -EFAULT;

	for (i = 0; i < ARRAY_SIZE(phy_option); i++) {
		if (!strncmp(buf, phy_option[i].string, strlen(phy_option[i].string))) {
			phy_option[i].cb(hiusbc);
			return count;
		}
	}

	return -EINVAL;
}

static const struct file_operations hiusbc_phy_fops = {
	.open = hiusbc_phy_open,
	.write = hiusbc_phy_write,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

void hiusbc_debugfs_init(struct hiusbc *hiusbc)
{
	struct dentry *root = NULL;
	struct dentry *file = NULL;

	root = debugfs_create_dir(dev_name(hiusbc->dev), usb_debug_root);
	if (!root) {
		hiusbc_dbg(HIUSBC_DEBUG_ERR, "Can't create 'hiusbc' debugfs\n");
		return;
	}
	hiusbc->root = root;

	hiusbc->regset = kzalloc(sizeof(*hiusbc->regset), GFP_KERNEL);
	if (!hiusbc->regset) {
		debugfs_remove_recursive(root);
		hiusbc->root = NULL;
		return;
	}

	hiusbc->regset->regs = hiusbc_regs;
	hiusbc->regset->nregs = ARRAY_SIZE(hiusbc_regs);
	hiusbc->regset->base = hiusbc->regs;

	debugfs_create_regset32("regdump", 0444, root, hiusbc->regset);

	file = debugfs_create_file("log_level", 0644, root, hiusbc, &hiusbc_log_level_fops);
	if (!file)
		pr_err("Can't create 'log_level' debugfs\n");

	file = debugfs_create_file("mode", 0644, root, hiusbc, &hiusbc_mode_fops);
	if (!file)
		pr_err("Can't create 'mode' debugfs\n");

	file = debugfs_create_file("testmode", 0644, root, hiusbc, &hiusbc_testmode_fops);
	if (!file)
		pr_err("Can't create 'testmode' debugfs\n");

	file = debugfs_create_file("link_state", 0644, root, hiusbc, &hiusbc_link_state_fops);
	if (!file)
		pr_err("Can't create 'link_state' debugfs\n");

	file = debugfs_create_file("maximum_speed", 0644, root, hiusbc, &hiusbc_maximum_speed_fops);
	if (!file)
		pr_err("Can't create 'maximum_speed' debugfs\n");

	file = debugfs_create_file("current_speed", 0644, root, hiusbc, &hiusbc_current_speed_fops);
	if (!file)
		pr_err("Can't create 'current_speed' debugfs\n");

	file = debugfs_create_file("cptest", 0644, root, hiusbc, &hiusbc_cp_test_fops);
	if (!file)
		pr_err("Can't create 'cptest' debugfs\n");

	file = debugfs_create_file("lpm", 0644, root, hiusbc, &hiusbc_lpm_fops);
	if (!file)
		pr_err("Can't create 'lpm' debugfs\n");

	file = debugfs_create_file("fpga_debug", 0644, root, hiusbc, &hiusbc_fpga_debug_fops);
	if (!file)
		pr_err("Can't create 'fpga_debug' debugfs\n");

	file = debugfs_create_file("noc_err", 0644, root, hiusbc, &hiusbc_noc_err_fops);
	if (!file)
		pr_err("Can't create 'noc_err' debugfs\n");

	file = debugfs_create_file("phy", 0644, root, hiusbc, &hiusbc_phy_fops);
	if (!file)
		pr_err("Can't create 'phy' debugfs\n");

	debugfs_create_x32("gen2_txdeemph_v48_cp13", 0644, root, &hiusbc->gen2_txdeemph_v48_cp13);
	debugfs_create_x32("gen2_txdeemph_v48_cp14", 0644, root, &hiusbc->gen2_txdeemph_v48_cp14);
	debugfs_create_x32("gen2_txdeemph_v48_cp15", 0644, root, &hiusbc->gen2_txdeemph_v48_cp15);
	debugfs_create_x32("gen2_txdeemph_v48_cp16", 0644, root, &hiusbc->gen2_txdeemph_v48_cp16);

	debugfs_create_x32("gen2_txdeemph_v36_cp13", 0644, root, &hiusbc->gen2_txdeemph_v36_cp13);
	debugfs_create_x32("gen2_txdeemph_v36_cp14", 0644, root, &hiusbc->gen2_txdeemph_v36_cp14);
	debugfs_create_x32("gen2_txdeemph_v36_cp15", 0644, root, &hiusbc->gen2_txdeemph_v36_cp15);
	debugfs_create_x32("gen2_txdeemph_v36_cp16", 0644, root, &hiusbc->gen2_txdeemph_v36_cp16);
}

void hiusbc_debugfs_exit(struct hiusbc *hiusbc)
{
	debugfs_remove_recursive(hiusbc->root);
	kfree(hiusbc->regset);
}
