/*
 * Copyright (c) 2024 HiSilicon (Shanghai) Technologies CO., LIMITED.
 *
 * uvc_zerocopy_vmalloc.c - an empty memory allocator to replace videobuf2-vmalloc.c
 *
 * Rewrite memops for USERPTR type of buffer, such that uvcvideo
 * driver itself gets buffer memory from MPP directly.
 *
 * Main changes include:
 * 1. cancel ioremap in get_userptr;
 * 2. USERPTR type of buffer has to work with MPP sdk, and vaddr returns 0;
 * 3. a simpler MMAP ops.
 */

#include <media/videobuf2-v4l2.h>
#include <media/videobuf2-memops.h>
#include <linux/refcount.h>

/* For USERPTR type of buffer, only field 'vaddr' is required (always 0). */
struct uvc_queue_vmalloc_buf {
	void *vaddr;
	refcount_t refcount;
	struct vb2_vmarea_handler handler;
};

/* -----------------------------------------------------------------------------
 * Required ops for MMAP types: alloc, put, num_users, mmap.
 */

static void uvc_zerocopy_vmalloc_put(void *buf_priv)
{
	struct uvc_queue_vmalloc_buf *buf = buf_priv;

	if (refcount_dec_and_test(&buf->refcount)) {
		vfree(buf->vaddr);
		kfree(buf);
	}
}

static void *uvc_zerocopy_vmalloc_alloc(struct device *dev, unsigned long attrs,
			       unsigned long size, enum dma_data_direction dma_dir,
			       gfp_t gfp_flags)
{
	struct uvc_queue_vmalloc_buf *buf;

	buf = kzalloc(sizeof(*buf), GFP_KERNEL | gfp_flags);
	if (!buf)
		return ERR_PTR(-ENOMEM);

	buf->vaddr = vmalloc_user(size);
	if (!buf->vaddr) {
		pr_debug("vmalloc of size %ld failed\n", size);
		kfree(buf);
		return ERR_PTR(-ENOMEM);
	}

	buf->handler.refcount = &buf->refcount;
	buf->handler.put = uvc_zerocopy_vmalloc_put;
	buf->handler.arg = buf;

	refcount_set(&buf->refcount, 1);
	return buf;
}

static int uvc_zerocopy_vmalloc_mmap(void *buf_priv, struct vm_area_struct *vma)
{
	struct uvc_queue_vmalloc_buf *buf = buf_priv;
	int ret;

	if (!buf) {
		pr_err("No memory to map\n");
		return -EINVAL;
	}

	ret = remap_vmalloc_range(vma, buf->vaddr, 0);
	if (ret) {
		pr_err("Remapping vmalloc memory, error: %d\n", ret);
		return ret;
	}

	/*
	 * Make sure that vm_areas for 2 buffers won't be merged together
	 */
	vma->vm_flags		|= VM_DONTEXPAND;

	/*
	 * Use common vm_area operations to track buffer refcount.
	 */
	vma->vm_private_data	= &buf->handler;
	vma->vm_ops		= &vb2_common_vm_ops;

	vma->vm_ops->open(vma);

	return 0;
}

static unsigned int uvc_zerocopy_vmalloc_num_users(void *buf_priv)
{
	struct uvc_queue_vmalloc_buf *buf = buf_priv;
	return refcount_read(&buf->refcount);
}

/* -----------------------------------------------------------------------------
 * Required ops for USERPTR types: get_userptr, put_userptr.
 */

static void *uvc_zerocopy_vmalloc_get_userptr(struct device *dev, unsigned long vaddr,
				     unsigned long size,
				     enum dma_data_direction dma_dir)
{
	struct uvc_queue_vmalloc_buf *buf;
 
	buf = kzalloc(sizeof(*buf), GFP_KERNEL);
	if (!buf)
		return ERR_PTR(-ENOMEM);
	buf->vaddr = 0;
	return buf;
}

static void uvc_zerocopy_vmalloc_put_userptr(void *buf_priv)
{
	struct uvc_queue_vmalloc_buf *buf = buf_priv;
	kfree(buf);
}

static void *uvc_zerocopy_vmalloc_vaddr(void *buf_priv)
{
	struct uvc_queue_vmalloc_buf *buf = buf_priv;
	return buf->vaddr;
}

const struct vb2_mem_ops uvc_zerocopy_vmalloc_memops = {
	.alloc			= uvc_zerocopy_vmalloc_alloc,
	.put			= uvc_zerocopy_vmalloc_put,
	.get_userptr	= uvc_zerocopy_vmalloc_get_userptr,
	.put_userptr	= uvc_zerocopy_vmalloc_put_userptr,
	.vaddr		    = uvc_zerocopy_vmalloc_vaddr,
	.mmap			= uvc_zerocopy_vmalloc_mmap,
	.num_users		= uvc_zerocopy_vmalloc_num_users,
};
EXPORT_SYMBOL_GPL(uvc_zerocopy_vmalloc_memops);
