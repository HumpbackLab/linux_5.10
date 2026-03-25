/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2023. All rights reserved.
 */

#include <linux/mfd/bsp_fmc.h>
#include <linux/mtd/fmc100.h>

set_read_quad(1, INFINITE, 100);
set_read_quad_addr(1, INFINITE, 100);

set_write_quad(0, 256, 100);

set_erase_sector_128k(0, _128K, 100);

static struct spi_drv spi_driver_general = {
	.wait_ready = spi_general_wait_ready,
	.write_enable = spi_general_write_enable,
	.qe_enable = spi_general_qe_enable,
};

/* some spi nand flash default QUAD enable, needn't to set qe enable */
__maybe_unused static struct spi_drv spi_driver_no_qe = {
	.wait_ready = spi_general_wait_ready,
	.write_enable = spi_general_write_enable,
};

/******************************************************************************
 * We do not guarantee the compatibility of the following device models in the
 * table.Device compatibility is based solely on the list of compatible devices
 * in the release package.
 ******************************************************************************/
struct spi_nand_info fmc_spi_nand_flash_table[] = {
	{
		.name      = "HY035-9901-0011",
		.id        = {0xe5, 0xf2},
		.id_len    = 2,
		.chipsize  = _256M,
		.erasesize = _128K,
		.pagesize  = _2K,
		.oobsize   = 128,
		.badblock_pos = BBP_FIRST_PAGE,
		.read      = {
			&read_quad(1, INFINITE, 100), /* 104MHz */
			0
		},
		.write     = {
			&write_quad(0, 256, 100), /* 104MHz */
			0
		},
		.erase     = {
			&erase_sector_128k(0, _128K, 100), /* 104MHz */
			0
		},
		.driver    = &spi_driver_general,
	},

	{
		.name      = "HY073-9901-0003",
		.id        = {0x0B, 0x12},
		.id_len    = 2,
		.chipsize  = _256M,
		.erasesize = _128K,
		.pagesize  = _2K,
		.oobsize   = 128,
		.badblock_pos = BBP_FIRST_PAGE,
		.read      = {
			&read_quad_addr(1, INFINITE, 100), /* 104MHz */
			0
		},
		.write     = {
			&write_quad(0, 256, 100), /* 104MHz */
			0
		},
		.erase     = {
			&erase_sector_128k(0, _128K, 100), /* 104MHz */
			0
		},
		.driver    = &spi_driver_general,
	},

	{   .id_len    = 0, },
};
