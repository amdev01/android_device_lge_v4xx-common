LOCAL_PATH := $(call my-dir)

# cm-14.1 all-makefiles-under is not recursive. This file is one level
# under v4xx-common, so the parent Android.mk picks it up and this then
# picks up packages/*/Android.mk (SimRecover).
include $(call all-makefiles-under,$(LOCAL_PATH))
