/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2023. All rights reserved.
 */

#ifndef _DRIVERS_MMC_NEBULA_QUIRK_IDS_H
#define _DRIVERS_MMC_NEBULA_QUIRK_IDS_H

#define MMC_CMDQ_FORCE_OFF        0x1
#define MMC_CMDQ_DIS_WHITELIST    0x2

#ifdef CONFIG_MMC_CQHCI
#include "card.h"
#include "host.h"
#include "quirks.h"

#define CID_MANFID_SANDISK_F      0x45
/*
 * Quirk cmdq for MMC products.
 */
static inline void __maybe_unused nebula_cmdq_quirk_mmc(struct mmc_card *card, int data)
{
	struct mmc_host *host = card->host;

	if (host != NULL) {
		host->caps2 |= (MMC_CAP2_CQE | MMC_CAP2_CQE_DCMD);
		pr_debug("Whitelist: match device %s\n", card->cid.prod_name);
	}
}

static const struct mmc_fixup mmc_cmdq_whitelist[] = {
	/* null, no remove */
	END_FIXUP
};

#endif /* CONFIG_MMC_CQHCI */

#endif /* _DRIVERS_MMC_BSP_QUIRK_IDS_H */
