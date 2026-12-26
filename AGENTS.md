# AGENTS.md - device/lge/v4xx-common

Family tree for LG G Pad 7.0 (`v400`, `v410`, `v480`, `v490`).
Per-SKU trees inherit this one. Shared facts belong here.

## Agent skills

Load the android_agents series before changing this tree:

1. `general`
2. every `user-*` skill
3. `device-tree-structure`, `device-bringup-overview`, `soc-qualcomm-general`,
   `kernel-general`, `proprietary-files`, `testing-how-to`, `source-tree-structure`

This tree is LineageOS 14.1 on msm8226. It is pre-Treble, Android.mk-based,
and on a CAF 3.4 kernel. The android_agents series targets the latest AOSP
version. Use those skills for method, then check every mechanism against
this tree. AIDL HALs, GKI, Treble/VINTF, dynamic partitions, APEX, Soong as
the default, Python extract-utils, and `hardware/qcom-caf/common` do not
apply here unless these 14.1 files already do the same thing. When a skill
and this tree disagree, this tree wins.

## Hardware identity

- `TARGET_BOARD_PLATFORM := msm8226`
- `ro.hardware` / `androidboot.hardware=v4xx`
- 32-bit ARM, Cortex-A7, 1 GiB RAM
- Wi-Fi SKUs: `v400`, `v480`. LTE SKUs: `v410`, `v490`

## Standing workarounds

- Keep `download_mode=0` and subsystem `restart_level=RELATED`. Default
  `download_mode=1` plus SSR `SYSTEM` turns a WCNSS or modem crash into EDL.
- LTE init must set the same RELATED set as the Wi-Fi SKUs, including WCNSS.
- Do not recover a wedged STA teardown by writing WCNSS SSR debugfs. That
  path has produced a full PS_HOLD reboot.
- `/proc/last_kmsg` is created only when ram_console finds a valid old
  buffer. Cold PMIC hard reset wipes that DRAM window.
- Kernels before 2026-12-26 request `PON_POWER_OFF_HARD_RESET` for empty
  reboot and panic. Newer ones arm a warm reset at boot to keep the log.
- This 3.4 kernel does not apply debugfs `genfscon` paths. Label debugfs
  nodes with `file_contexts` plus `restorecon`.
- Magisk on these tablets is v30.1 only.

## Do not

- Do not write bootloader or other non-Android partitions.
- Do not re-extract the common proprietary list from one SKU dump.
- Do not start a full ROM build unless the user allows it.
