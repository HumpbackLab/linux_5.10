/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2024. All rights reserved.
 */

#ifndef __HIUSBC_HOST_H
#define __HIUSBC_HOST_H

#include "hiusbc_core.h"

#define HIUSBC_HOST_RESOURCE_NUM 2
#define HIUSBC_HOST_XHCI_REG_END 0x2fff

int hiusbc_host_init(struct hiusbc *hiusbc);
void hiusbc_host_exit(struct hiusbc *hiusbc);

#endif /* __HIUSBC_HOST_H */
