/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2023. All rights reserved.
 */

#include <linux/mtd/spi-nor.h>

#include "core.h"

static const struct flash_info general_parts[] = {
	{ "py25q128ha", INFO(0x852018, 0, 64 * 1024, 256,
			     SPI_NOR_NO_FR | SPI_NOR_SKIP_SFDP) },
};

static void spinor_default_init(struct spi_nor *nor)
{
}

static const struct spi_nor_fixups general_fixups = {
	.default_init = spinor_default_init,
};

const struct spi_nor_manufacturer spi_nor_general = {
	.name = "general",
	.parts = general_parts,
	.nparts = ARRAY_SIZE(general_parts),
	.fixups = &general_fixups,
};
