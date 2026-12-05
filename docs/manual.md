# androidprocmon user manual

**Contents**

* [How to use it](#how-to-use-it)
  * [Monitor some process](#monitor-some-process)
  * [CPU](#cpu)
  * [Device](#device)
  * [Files](#files)
  * [ADB logcat viewer](#adb-logcat-viewer)
* [Configuration](#configuration)
  * [Translations](#translations)
  * [ADB place](#adb-place)
  * [Devices, problems and Wi-Fi](#devices-problems-and-wi-fi)
  * [Screenshots and screen recording](#screenshots-and-screen-recording)
  * [Console (Execute)](#console-execute)
  * [Command history](#command-history)
  * [Filter list](#filter-list)
  * [Chart Rules](#chart-rules)

## How to use it

First at all you need to enable USB debugging to do that:

1. Go to android settings and scroll down;

2. If you see "Developers Options" then tap on it and continue from step 6;

3. To enable "Developers Options" go to "About Phone" and tap on it;

4. Scroll down and find "Build Number" tap on it a lot of time until you will see message "you are developer";

5. Go back to root of settings and find "Developers Options" tap on it;

6. Enable "Developers Options" by toggling switch on top of page;

7. Scroll down and find "USB debugging" switch on it by switching toggle to the right.

Now you can run application.

### Monitor Some process

If everything fine you will see devices list on the top of "ADB manager" tab after start, there is refresh button to update list of devices if connected after application start.

 1. Select device what you want a deal with (the list at the top of "ADB manager").
 

 2. Go to "Process List" section and press refresh button to get the process list from device
   * Note: maybe you will see message on your android device about accept connection. Accept it, mark remember if you want, and press refresh again.
   * "Auto" keeps the list up to date (every few seconds, the pause is next to it); the sort, the filter, the selected process and the scroll position stay while it updates.
   * Click a column to sort by it (again - the other way round), Shift+click (or Ctrl+click) to sort by one more column; numbers sort as numbers.
   * The filter box shows the processes where any column contains the text: a name, a user, a PID.
   * Right click on a process, as in a task manager: "Threads..." (the threads and the CPU each uses), "Open files..." (the Files tab), End (SIGTERM), Kill (SIGKILL), Pause/Resume (SIGSTOP/SIGCONT), Priority (nice -20...19) and, for an app, "Force-stop app" (`am force-stop`). Without root Android allows these only on the shell's own processes: "As root (su)" at the bottom of the menu runs them with su on a rooted device; an app can always be force-stopped. Ending a part of Android (system_server, zygote...) is asked first: the device restarts.
   
     <img src="screenshots/processes.png" width="70%"></img>

 3. Select the process that you want to monitor, right click on it and select "Monitor Process" from context menu
 

 4. This process will be automatically added "Top Process Stat Log" and "Dumpsys Proc meminfo" sections. Arrows on them will be green to indicate that monitoring active.
   * lineedit to enter process name; several processes separated by commas (`com.example.app, com.example.app:remote`) are monitored by one top, a row of each every round and a csv file of each. The charts follow one of them, chosen in the box next to the names (choosing another starts the charts again). "Monitor Process" in the process list while the top monitor runs adds that process;
   * delay how often request data, default is 5 seconds;
   * "Stop" button to stop monitoring;
   * "Log" checkbox if marked then write to file (marked by default);
   * "Clear" button to clear stats in table;
   * "100% = device" (top): toybox top counts every core as 100% ("800%cpu" on 8 cores), ticked the charts show CPU as a part of the whole device; the table and the csv keep top's values.
    Exactly the same set of elements for dumpsys section.
    
 5. Now you can go to "Chart Manager" tab
    Here you will see online data on charts. 
    Every chart can be detached and placed back by double clicking on window header. While a chart is detached, its place shows a note with a "Put it back" button.

   * There is "Range" spinbox. You can set start size in minutes of plot area, as much as more data added it will compress it to fit into plot area. Flow checkbox (on by default) allow you to left only last data of range, so if range 10 minutes then only last 10 minutes will be on chart.

   * "Move/zoom" button beside "Fit all charts" (off by default): when it is off, the charts stay put and the mouse wheel over a chart scrolls the charts' page. Turn it on to move a chart by dragging and zoom it with the wheel.

   * Another possibility it's to save all charts as images by pressing button with floppy icon: a notice at the bottom says where they went (click it to open the folder) and fades by itself
   
   <img src="screenshots/charts.png" width="70%"></img>

 6. All logged data and images are saved to "stats" folder
 
   * by default inside the user dir: `~/androidprocmon/stats` (Windows `C:\Users\<user>\androidprocmon\stats`)
   * another folder can be chosen in Settings > Data folder
   * the folder buttons next to "Log" (top and dumpsys) and in the charts toolbar open the folder of the current run
   
   Inside "stats" folder you will find folders with dates:
   
   dd.MM.yyyy_hh.mm.ss.xxx
   
   Inside each folder there .csv log files for top and dumpsys tables:
   
   NameOfProcess_pid_top.csv
   NameOfProcess_pid_dumpsys.csv

   The first column is the time of the row, ISO 8601 with milliseconds: `2026-11-29 10:00:00.123` (up to 0.92 it was `29/11/2026_10:00:00`). The tables show it the same way, the charts use it for their time axis.
   
   Images are saved here in the "saved_charts" folder and arranged by folders with date when save button has been pressed.
   
   ### CPU
   The "CPU" tab next to the charts reads the device's CPU every few seconds (Start, the pause next to it):
   * the load of the device and of every core (user, system, IO wait), from `/proc/stat`;
   * each core's frequency, its range and governor; cores switched off are shown as such;
   * the temperatures, when the device lets them be read (most need root);
   * charts of all that (made for the device's cores), `cpu.csv` in the run's folder when "Log" is ticked (-1: a core switched off).

   <img src="screenshots/cpu.png" width="70%"></img>

   ### Device
   The "Device" tab tells what the device is, read when the tab is opened for a device (again with Refresh):
   * the model, serial, Android and its security patch, the build and its fingerprint, baseband, bootloader, kernel, uptime, encryption;
   * the chip, its cores (switched off ones too) in clusters with their types (Cortex-A53, Samsung M1...) and frequencies, the governor, the GPU and OpenGL ES;
   * memory, swap, battery (level, status, health, temperature, voltage), display (resolution, density, both also as overridden, refresh rate), the network interfaces that are up, the main storage;
   * copy all as text, a single value or line from the right click menu, save as text or JSON into the run's folder.

   <img src="screenshots/device.png" width="70%"></img>

   ### Files
   The "Files" tab:
   * **File activity**, what happens to files, live, with a filter by path and csv export:
     * a folder (and its subfolders): files created, written, renamed, deleted, by any app. Shared storage (`/sdcard`, an app's `/sdcard/Android/data/<package>`) needs no root; an app's private folder (`/data/data/<package>`) needs "As root" on a rooted device, or is read as the app (`run-as`) when the app is debuggable. Reads and closes (a lot of them) are shown when asked.
     * a process: the files it has open, which it opens and closes, how much it reads and writes. "Open files..." in the process list's menu starts it for that process. Without root Android shows only the shell's own processes and those of debuggable apps (read as the app with `run-as`, as a developer's own build is); any other app's needs "As root". A restarted app is found again by its name.
   * **Partitions**: every mounted one with its type, read-only or not, size, used, free and a usage bar ("All" also shows the ones in memory).
   * **Disk I/O**: read and write rate and busy time of each disk, charts and `diskio.csv`.
   * **Apps**: every app with its size (code, data on Android 9+, cache) as Android counted it last, whether the user installed it or it is a part of the system, sortable and filterable, and the totals.
     * **Install APK...**, or an APK dropped on the list: `adb install` keeping the app's data; why it failed in words, and an older version over a newer one when you agree.
     * right click: the app's open files, its folder in Browse, force-stop, uninstall, copy the package. Uninstalling asks in a window where "Yes, uninstall" has to be ticked first (Enter is Cancel). A part of the system is uninstalled for the phone's user only (`pm uninstall --user 0`): its copy in the system stays, and "Restore system app..." lists the ones removed and brings one back (`cmd package install-existing`, Android 7 and newer).
   * **Browse**: the device's folders. Open folders (links too), go up (Backspace), type a path, or pick a place (shared storage, Downloads, Camera, `/data/local/tmp`, `/`).
     * **Pull...** copies the chosen files and folders to the computer (double click on a file too); **Push...**, or files dropped on the list, copy into the folder shown. Rename (F2), delete (asked first), new folder, copy the path, and "Watch file activity" in a folder.
     * An app's own folder (`/data/data/<package>`) is read as the app (`run-as`) when it is debuggable, anything as root with "Root" on a rooted device. Through them files are copied to the computer one by one (checked against their size); adb push writes as the shell, so push into `/sdcard` or `/data/local/tmp` first.

   <img src="screenshots/files.png" width="49%"></img> <img src="screenshots/partitions.png" width="49%"></img>

   ### ADB logcat viewer
   There is possibility to view logcat.
   Simply mark "Enable" checkbox on the top left corner. And application will start logcat.
   Below there is another "Enable" checkbox related to filter section it will filter all messages by word or regexp.
   It is sometimes very useful to filter just some exceptions.

   The controls are in one row above the log:
   * which logs (default, all, main, system, crash, events, radio), the lowest level shown, tags (parts, separated by commas), an app (its package name) or PIDs. An app can be asked for before it runs: it is followed from the system's "Start proc" line on, and when it crashes and starts again with another PID, what it wrote before the crash stays in the view together with the system's lines about it (started, died, crashed, not responding); a crash or an ANR is also said in a notice;
   * search: marked in the log, Enter for the next, Shift+Enter for the previous, Ctrl+F to get there;
   * pause (lines keep coming in and show when it goes on), clear the view, clear the device's log, save the lines shown into the data folder;
   * focus: only the log, Esc or the button in its corner brings the controls back.

   Lines are coloured by level; the lines of a crash (an app's fatal exception, a native crash, an ANR) are on a red ground. The line between the log and the filter section can be dragged, or the filter section hidden. The view keeps the last 50000 lines (Settings > Logcat lines kept).
   
   <img src="screenshots/logcat.png" width="70%"></img>

## Configuration
### Translations
Included languages are only:

English - androidprocmon_en

Ukrainian - androidprocmon_uk_UA

.ts-translations, .qm-compiled translations

So .ts translations files you can use to create your own translation.

Compiled translations .qm should be placed inside "lang" folder which should be placed beside binary.

### ADB place

The main component of this tool it's adb.

There is few predefined locations of adb tool but the better way to place it beside binary (exe file). So application will definitely find it.

adb is not included: it is Google's, and the Android SDK terms do not allow passing it on with another program. Instead **Tools → Get Android platform-tools (adb)…** (or **Download…** in Settings) shows Google's terms and, once you agree, downloads the latest Platform-Tools from Google, checks it and sets it as the adb to use. It goes into `~/.local/share/androidprocmon` on Linux, `~/Library/Application Support/androidprocmon` on macOS and `AppData\Local\androidprocmon` on Windows. When no adb is found at all, the status bar offers the same.

On Linux your distribution's package is the better choice, it updates with the system: `sudo apt install adb` (Debian, Ubuntu), `sudo dnf install android-tools` (Fedora), `sudo pacman -S android-tools` (Arch).

### Devices, problems and Wi-Fi

The device list follows plugging in and out by itself (no Refresh needed) and shows every device adb sees, also the ones it cannot use yet: an unauthorized phone, an offline one, one Linux has no USB permission for. A line under the list says what is wrong and what to do (accept "Allow USB debugging?", install udev rules, get adb...). When the phone goes away, the top and dumpsys monitors stop, and start again when it is back.

**Wi-Fi...** next to Refresh (or Tools > Connect over Wi-Fi):

* Android 11 and newer: on the phone open Developer options > Wireless debugging > "Pair device with pairing code", type the address and the code, Pair. The address to connect to is found by itself when the network allows (mDNS), otherwise type the one shown on the Wireless debugging screen and Connect.
* Any Android: with the phone on USB and on Wi-Fi, "Switch to Wi-Fi" makes it listen on port 5555 and connects to it; the cable can go. It listens until the phone restarts.

### Screenshots and screen recording

**Screenshot** next to the device list (or Tools > Take a screenshot, Ctrl+Shift+S) saves the device's screen as a PNG into the data folder of this run and copies it to the clipboard; the notice opens it.

**Record** (Tools > Record the device's screen, Ctrl+Shift+R) records the screen with the device's `screenrecord`; the button counts the time and stops it, at the latest after 3 minutes (screenrecord's own limit). The video is made in `/data/local/tmp`, copied into the data folder as an MP4 and removed from the device. A screen that does not change gives few frames: screenrecord only records what moves.

### Console (Execute)

The console keeps a shell open on the device, so `cd` and variables stay between commands; the prompt shows the device, the folder and `$` (`#` as root).

* Up/Down go through the history, Ctrl+R shows the history containing what is typed, Tab completes paths on the device (several matches are listed);
* Ctrl+C (or the stop button) stops a command that does not end (`logcat`, `top`): the shell starts again in the same folder; Ctrl+L clears;
* "+" opens another console tab with a shell of its own;
* "SU" runs as root (it says so when the device has no `su`); "Use Loop" runs the last command again every few seconds;
* "Snippets" puts a quick command into the command line (packages, force-stop, keys, screenshot, battery...). Your own: a file "console_snippets" in the config folder, a line `name|command` each;
* find in the output (Ctrl+F), save it into the data folder.

### Command history

File "exec_history" is created automatically to log commands that executed on "Execute" so it's some kind of ".bash_history". 

So it's simply list of strings. File placed beside binary.

### Filter list

File "filters_list" its purpose is to save filters list to filter logcat messages.

Can be created manually. File placed beside binary.

It is csv like file and has next format:

```
FILTER,isRegex

FILTER - it's a word or regex to filter logcat;
isRegex - true/false is it regular expression or not.
```

### Chart Rules

The rules which charts appear and what they draw are built in ("chart_rules.json" in the sources), so each new version brings its improved rules.

For charts of your own copy that file as "force_chart_rules.json" into the config folder (Linux `~/.config/androidprocmon`, macOS `~/Library/Preferences/androidprocmon`, Windows `AppData\Local\androidprocmon`) and change it: it is used instead of the built-in rules as long as it reads; a broken one is reported and the built-in rules are used. Delete it to go back to the built-in rules. (Older versions copied the rules to "chart_rules.json" there and used that copy for good: an unchanged copy is removed, a changed one is kept as "force_chart_rules.json".)

Attention rules handler very stupid  so it can work improperly, maybe later I will reimplement it.

A value a rule cannot find (-1) is drawn as a gap. On a chart: the values under the cursor show the time with milliseconds, a click freezes them, with "Move/zoom" on dragging moves the chart and the wheel zooms, a double-click (or "Fit all charts" in the toolbar) brings back following the newest data.

Format next:
- two main objects "toprules" and "dumpsysrules";
- inside each section there is "charts" array of chart objects:
 - "chart" name of chart dock window;
 - "description" simple description;
 - "legend" name of chart over plot area;
 - "vaxislabel" axis lable actually what we are measuring.
- "graphs" array of graph (lines) objects:
 - "name" actually name of line;
 - "rule" actually what will be used as value for this line, it's name of column from the top and dumpsys table, can be used some simple operations like sum, division, multiplication (just try how it works and maybe you will find which one will work).

Example:
```json
{
"toprules":{"charts":[
{"chart":"CPU","description":"Total CPU load vs Process","legend":"CPU load","vaxislabel":"percents %","graphs":[{"name":"[CPU User+System]","rule":"CPU(User)\\+CPU(System)"},{"name":"[CPU User]","rule":"CPU(User)"},{"name":"CPU process","rule":"CPU%"}]}
]},
"dumpsysrules":{"charts":[
{"chart":"Pss_Total","description":"","legend":"TOTAL|Pss_Total","vaxislabel":"kB","graphs":[{"name":"Pss_Total","rule":"TOTAL|Pss_Total"}]},
{"chart":"Private_Dirty","description":"","legend":"TOTAL|Private_Dirty","vaxislabel":"kB","graphs":[{"name":"Private_Dirty","rule":"TOTAL|Private_Dirty"}]}
]}
}
```
