# SPDX-License-Identifier: GPL-2.0
uvcvideo-objs  := uvc_driver.o uvc_queue.o uvc_v4l2.o uvc_video.o uvc_ctrl.o \
		  uvc_status.o uvc_isight.o uvc_debugfs.o uvc_metadata.o
ifeq ($(CONFIG_MEDIA_CONTROLLER),y)
uvcvideo-objs  += uvc_entity.o
endif

ifeq ($(CONFIG_ARCH_BSP),y)
ifeq ($(CONFIG_ARCH_HI3511CV100),y)
uvcvideo-objs  += uvc_zerocopy_vmalloc.o
endif
endif

obj-$(CONFIG_USB_VIDEO_CLASS) += uvcvideo.o
