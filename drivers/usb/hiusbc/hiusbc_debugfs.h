/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2024. All rights reserved.
 */

#ifndef __HIUSBC_DEBUGFS_H
#define __HIUSBC_DEBUGFS_H

#include "hiusbc_core.h"

#ifdef CONFIG_DEBUG_FS
void hiusbc_debugfs_init(struct hiusbc *hiusbc);
void hiusbc_debugfs_exit(struct hiusbc *hiusbc);
#else
static inline void hiusbc_debugfs_init(struct hiusbc *hiusbc)
{
	return;
}

static inline void hiusbc_debugfs_exit(struct hiusbc *hiusbc)
{
	return;
}
#endif
#endif /* __HIUSBC_DEBUGFS_H */
