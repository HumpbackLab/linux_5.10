/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2024. All rights reserved.
 */

#ifndef __HIUSBC_REQ_H
#define __HIUSBC_REQ_H

#include <linux/usb/ch9.h>
#include "hiusbc_core.h"

int hiusbc_handle_std_req(struct hiusbc *hiusbc, const struct usb_ctrlrequest *setup);
int hiusbc_req_set_test_mode(struct hiusbc *hiusbc, u8 mode);

#endif /* __HIUSBC_REQ_H */
