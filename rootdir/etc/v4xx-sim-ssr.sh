#!/system/bin/sh
# Ask init to restart MPSS so UIM re-detects a physically reinserted SIM.
# No card-detect GPIO on v410/v490 — hot-insert stays ABSENT until that
# restart or a full reboot. init.v4xx.rc must set modem restart_level to
# RELATED and download_mode to 0 before the debugfs write. Writing
# "restart" while the level is still SYSTEM panics into EDL.
setprop sys.radio.modem_ssr 1
exit 0
