Hand-written fixtures for flavors the test device (Android 8, toybox 0.7.3) can't produce.
They follow the real output layouts but were not captured from a device; replace them with
real captures when such a device/emulator is available (keep the file names).

old_*      : pre-Android 8 toolbox top (topVersion "" path) and old dumpsys meminfo layout
busybox_*  : busybox top on a toybox 0.7.x device (topCommand " busybox top ")
dumpsys_android10.txt : Android 10+ meminfo with Rss column, App Summary with Rss(KB), TOTAL PSS/RSS line
adb_devices_states.txt : every device state adb prints, plus daemon start lines
logcat_threadtime.txt  : logcat lines incl. html special chars and default filter matches
adb_devices_l_states.txt : adb devices -l with every state, an mDNS (Wi-Fi debugging) device, an emulator
ip_addr_wlan0.txt : ip -f inet addr show wlan0 in the SM-G930F's layout (CRLF), address made up
chart_rules_0.95.json - the built-in chart_rules.json of 0.8 to 0.95 (commit b758510), as the copies older versions left in the config folder
