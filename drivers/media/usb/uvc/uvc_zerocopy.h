/*
 * Copyright (c) 2024 HiSilicon (Shanghai) Technologies CO., LIMITED.
 *
 * uvc_zerocopy.h
 */

#ifndef _UVC_ZEROCOPY_H_
#define _UVC_ZEROCOPY_H_

#include <media/videobuf2-core.h>

#if defined(CONFIG_ARCH_BSP) && defined(CONFIG_ARCH_HI3511CV100)
struct uvc_zerocopy_mem {
	uintptr_t subsidiary_info_addr;
	uintptr_t frame_addr;
	uint32_t subsidiary_info_size;
	uint32_t frame_size;

	uint32_t success; /* filled internally */
};

// should only work with bulk transfer and USERPTR type of buffer
typedef int32_t (*fn_mpp_get_mem)(const u8 *data, int32_t len, uint32_t vb2_buf_idx, uint32_t frame_seq,
								  struct uvc_zerocopy_mem *zerocopy_mem);
typedef void (*fn_mpp_release)(uint32_t vb2_buf_idx, uint32_t frame_seq, bool need_send);
// empty memops for USERPTR type of buffer
extern const struct vb2_mem_ops uvc_zerocopy_vmalloc_memops;
#endif

#endif