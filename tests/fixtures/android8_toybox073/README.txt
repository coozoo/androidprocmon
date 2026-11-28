Device: Samsung SM-G930F, Android 8.0.0, SDK 26
`top --version` -> "toybox 0.7.3--android"; `busybox top --version` -> "/system/bin/sh: busybox: not found"

The busybox probe output contains "busybox", so adbViewer picks topCommand " busybox top " and stores
topVersion = "/system/bin/sh: busybox: not found" (busybox branch everywhere). Every top command then fails.

real_*     : commands exactly as the app runs them on this device (busybox branch), stderr merged
toybox_*   : commands of the toybox branch (what a correctly detected toybox device runs)
dumpsys_*  : dumpsys meminfo (independent of top detection)
*.chunks   : raw stdout chunks as read from the stream, one JSON string per line
Third-party package names and the serial were replaced (com.example.*, 0123456789abcdef).
