Device: Samsung SM-G930F, Android 8.0.0, SDK 26
`top --version` -> "toybox 0.7.3--android"; `busybox top --version` -> "/system/bin/sh: busybox: not found"

Without busybox the app uses toybox top: topVersion "toybox 0.7.3--android", topCommand " top "
(before the fix the probe's "busybox: not found" was taken for busybox and every top command failed).

toybox_*   : commands exactly as the app runs them on this device (toybox branch)
dumpsys_*  : dumpsys meminfo (independent of top detection)
*.chunks   : raw stdout chunks as read from the stream, one JSON string per line
Third-party package names and the serial were replaced (com.example.*, 0123456789abcdef).
toybox_proclist_stream.txt : two rounds of the process list's auto-update loop
  (`while true; do top -n 1 -d 1 -b -o ...; echo __APM_FRAME__; sleep N; done`), as adb returns it
adb_devices_l.txt : adb devices -l (serial replaced)
dumpsys_system_server.txt : dumpsys meminfo system_server (no "** MEMINFO in pid" line)
