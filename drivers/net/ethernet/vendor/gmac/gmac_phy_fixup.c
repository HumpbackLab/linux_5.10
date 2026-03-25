/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2023. All rights reserved.
 */

#include "gmac_phy_fixup.h"

static int id221550_phy_fix(struct phy_device *phy_dev)
{
	u32 v;
	int ret;

	if (phy_dev->interface != PHY_INTERFACE_MODE_RMII)
		return 0;

	ret = phy_read(phy_dev, 0x1F);
	if (ret < 0)
		return ret;
	v = ret;
	v |= (1 << 7); /* set bit 7, phy RMII 50MHz clk; */
	phy_write(phy_dev, 0x1F, v);

	ret = phy_read(phy_dev, 0x16);
	if (ret < 0)
		return ret;
	v = ret;
	v |= (1 << 1); /* set phy RMII override; */
	phy_write(phy_dev, 0x16, v);

	return 0;
}

static int id221560_phy_fix(struct phy_device *phy_dev)
{
	u32 v;
	int ret;

	if (phy_dev->interface != PHY_INTERFACE_MODE_RMII)
		return 0;

	ret = phy_read(phy_dev, 0x1F);
	if (ret < 0)
		return ret;
	v = ret;
	v |= (1 << 7); /* set bit 7, phy RMII 50MHz clk; */
	phy_write(phy_dev, 0x1F, v);

	return 0;
}

static int unknown_phy_fix(struct phy_device *phy_dev)
{
	u32 v;
	int ret;

	if (phy_dev->interface != PHY_INTERFACE_MODE_RMII)
		return 0;

	ret = phy_read(phy_dev, 0x1F);
	if (ret < 0)
		return ret;
	v = ret;
	v |= (1 << 7); /* set bit 7, phy RMII 50MHz clk; */
	phy_write(phy_dev, 0x1F, v);

	return 0;
}

static int id1cc915_phy_fix(struct phy_device *phy_dev)
{
	u32 v;
	int ret;

	/* select Extension page */
	phy_write(phy_dev, 0x1f, 0x7);
	/* switch ExtPage 164 */
	phy_write(phy_dev, 0x1e, 0xa4);

	/* config RGMII rx pin io driver max */
	ret = phy_read(phy_dev, 0x1c);
	if (ret < 0)
		return ret;
	v = ret;
	v = (v & 0xff03) | 0xfc;
	phy_write(phy_dev, 0x1c, v);

	/* select to page 0 */
	phy_write(phy_dev, 0x1f, 0);

	return 0;
}

static void hy023phy_ext_write(struct phy_device *phydev, u16 reg, u16 val)
{
	if (phy_write(phydev, HY023_MII_EXT_ADDR, reg) != 0) {
		pr_err("%s: Failed to assign 0x%x to register 0x%x\n", __func__, reg, HY023_MII_EXT_ADDR);
		return;
	}

	if (phy_write(phydev, HY023_MII_EXT_DATA, val) != 0)
		pr_err("%s: Failed to assign 0x%x to register 0x%x\n", __func__, val, HY023_MII_EXT_DATA);
}

static int hy023phy_phy_fix(struct phy_device *phydev)
{
	/* Optimize long UTP cable performance */
	hy023phy_ext_write(phydev, 0x52, 0x231d); /* Assign 0x231d to extended register 0x52 */

	/* Optimize UTP electrical port performance */
	hy023phy_ext_write(phydev, 0x51, 0x04a9); /* Assign 0x04a9 to extended register 0x51 */
	hy023phy_ext_write(phydev, 0x57, 0x274c); /* Assign 0x274c to extended register 0x57 */

	return genphy_soft_reset(phydev);
}

void gmac_phy_register_fixups(void)
{
	phy_register_fixup_for_uid(PHY_ID_UNKNOWN, DEFAULT_PHY_MASK, unknown_phy_fix);
	phy_register_fixup_for_uid(PHY_ID_221550, DEFAULT_PHY_MASK, id221550_phy_fix);
	phy_register_fixup_for_uid(PHY_ID_221560, DEFAULT_PHY_MASK, id221560_phy_fix);
	phy_register_fixup_for_uid(PHY_ID_1CC915, PHY_ID_MASK_1FFFFF, id1cc915_phy_fix);
	phy_register_fixup_for_uid(PHY_ID_HY023_4304_0008, ANY_PHY_ID_MASK, hy023phy_phy_fix);
}

void gmac_phy_unregister_fixups(void)
{
	phy_unregister_fixup_for_uid(PHY_ID_UNKNOWN, DEFAULT_PHY_MASK);
	phy_unregister_fixup_for_uid(PHY_ID_221550, DEFAULT_PHY_MASK);
	phy_unregister_fixup_for_uid(PHY_ID_221560, DEFAULT_PHY_MASK);
	phy_unregister_fixup_for_uid(PHY_ID_1CC915, PHY_ID_MASK_1FFFFF);
	phy_unregister_fixup_for_uid(PHY_ID_HY023_4304_0008, ANY_PHY_ID_MASK);
}
