LOCAL_PATH := $(call my-dir)

CORE_DIR := $(LOCAL_PATH)/..

SOURCES_C :=

# 7zip
CFLAGS += -DHAVE_7ZIP -D_7ZIP_ST

# CHD
HAVE_CHD = 1

include $(CORE_DIR)/Makefile.common

# Optional JIT (ndk-build HAVE_JIT=1): AArch64 and x86-64 only, nothing of this
# is built otherwise.
ifeq ($(HAVE_JIT),1)
ifneq (,$(filter $(TARGET_ARCH_ABI),arm64-v8a x86_64))
CFLAGS += -DJIT -DWANT_JIT -I$(CORE_DIR)/retrodep/jit -I$(CORE_DIR)/sources/src/jit -include $(CORE_DIR)/retrodep/jit/jit_conf_libretro.h
SOURCES_C += $(CORE_DIR)/retrodep/jit/compemu.c $(EMU)/jit/compstbl.c $(CORE_DIR)/retrodep/jit/compemu_support.c $(CORE_DIR)/retrodep/jit/compemu_fpp.c $(CORE_DIR)/retrodep/jit/jit_glue_libretro.c $(CORE_DIR)/retrodep/jit/jit_lowmem_libretro.c
JIT_LDLIBS := -lm
endif
endif

COREFLAGS := -DANDROID -D__LIBRETRO__ -DUSE_LIBRETRO_VFS $(CFLAGS) $(INCFLAGS) -I$(LOCAL_PATH)/include

include $(CLEAR_VARS)
LOCAL_MODULE    := retro
LOCAL_SRC_FILES := $(SOURCES_C)
LOCAL_CFLAGS    := -std=gnu99 $(COREFLAGS)
LOCAL_LDFLAGS   := -Wl,-version-script=$(CORE_DIR)/libretro/link.T
LOCAL_LDLIBS    := -lz $(JIT_LDLIBS)
LOCAL_DISABLE_FORMAT_STRING_CHECKS := true
LOCAL_ARM_MODE  := arm
include $(BUILD_SHARED_LIBRARY)
