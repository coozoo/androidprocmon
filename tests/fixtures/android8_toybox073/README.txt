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
cpu_rounds.txt : two rounds of the CPU monitor's loop (CpuStats::streamCommand), 2 s apart;
  cpu6 and cpu7 offline (no /proc/stat line, no cpufreq), the thermal zones need root (none listed)
threads_system_server.txt : two rounds of the thread view's loop for system_server, 2 s apart
  (dumpsys meminfo running meanwhile: one binder thread busy); /proc/stat before and after the threads
toybox_loop_systemui.txt : two rounds of the top monitor's round loop (toybox 0.7 repeats its first
  frame in batch mode, so top -n 1 runs once a round), with the thread count lines
