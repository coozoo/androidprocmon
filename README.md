[<img src="https://github.com/coozoo/androidprocmon/actions/workflows/build_all.yml/badge.svg"></img>](https://github.com/coozoo/androidprocmon/releases/latest)
[<img src="https://github.com/coozoo/androidprocmon/actions/workflows/tests.yml/badge.svg"></img>](https://github.com/coozoo/androidprocmon/actions/workflows/tests.yml)
[<img src="https://copr.fedorainfracloud.org/coprs/yura/androidprocmon/package/androidprocmon/status_image/last_build.png"></img>](https://copr.fedorainfracloud.org/coprs/yura/androidprocmon/)

# Android Process Monitor (androidprocmon)

## Summary
It's a tool that allow monitoring of android application with logging possibility through ADB. Actually it's some kind of UI for adb and tools on android device - top and dumpsys. There is chart representation of live data, possibility to execute command on device and some kind of interface for logcat. So it's very good when you need to test your application on android device and monitor resources.

<img width="1920" height="1054" alt="image" src="https://github.com/user-attachments/assets/b9ac314f-1484-4dc2-a971-0077368bc856" />


## Support Ukraine

🇺🇦 Ukraine is fighting for its independence against an empire: russia's full-scale invasion, begun
in 2022. If this program is useful to you, please consider helping Ukraine's defenders through
[Come Back Alive](https://savelife.in.ua/en/donate-en/#donate-army-card-once), one of the
largest and most trusted foundations supporting them.

The program links to this section rather than to a fund directly: a link inside a binary can
be swapped for a fake one by whoever repackages it, while this page is public and its history
can be checked.

## Installation

Precompiled RPMs (Fedora,RHEL etc) can be found in COPR click below:

[<img src="https://copr.fedorainfracloud.org/coprs/yura/androidprocmon/package/androidprocmon/status_image/last_build.png"></img>](https://copr.fedorainfracloud.org/coprs/yura/androidprocmon/)

```
$ sudo dnf copr enable yura/androidprocmon
$ sudo dnf install androidprocmon
```

Ubuntu add repo

```
sudo add-apt-repository ppa:coozoo/androidprocmon
sudo apt update
sudo apt-get install androidprocmon
```

You can get precompiled package for other OS here:

[<img src="https://github.com/coozoo/androidprocmon/workflows/Release_Version/badge.svg"></img>](https://github.com/coozoo/androidprocmon/releases/latest) [<img src="https://github.com/coozoo/androidprocmon/actions/workflows/tests.yml/badge.svg"></img>](https://github.com/coozoo/androidprocmon/actions/workflows/tests.yml)

If you prefer to compile it by yourself then see below. 

### Windows
Suppose you have installed and configured:
* git
* QT + MinGW (not sure that with MSVC it will works)

Perform next steps:
 1. Download sources to your project dir:
 
 `
 git clone https://github.com/coozoo/androidprocmon
 `

 2. Open QtCreator
And open androidprocmon.pro
 3. Compile
 
  Optionally if you want to run it outside qtcreator:
  
 4. place generated exe file to separate directory and run from command line (or perform manual copy of ddls):
   
   `windeployqt androidprocmon.exe`

**Windows build under Wine** (for trying the Windows build on Linux; Windows itself needs none of
this). Qt reads each screen's color profile with `WcsCreateIccProfile`, which Wine does not have:
at start Wine prints "unimplemented function mscms.dll.WcsCreateIccProfile", Qt is left without a
screen, and the program crashes a moment later (a page fault reading address 8). Either:

* move the profile away, Qt then takes sRGB, the same to the eye:

  ```bash
  mv ~/.wine/drive_c/windows/system32/spool/drivers/color/"srgb color space profile.icm" ~/
  ```

* or use Windows' own `mscms.dll`, out of the Windows 7 SP1 update (winetricks keeps it in its
  cache once a verb has needed it; else download it from Microsoft, about 900 MB):

  ```bash
  SP1=~/.cache/winetricks/win7sp1/windows6.1-KB976932-X64.exe
  [ -f "$SP1" ] || { mkdir -p "$(dirname "$SP1")" && wget -O "$SP1" http://download.windowsupdate.com/msdownload/update/software/svpk/2011/02/windows6.1-kb976932-x64_74865ef2562006e51d7f9333b4a8d45b7a749dab.exe; }
  echo "f4d1d418d91b1619688a482680ee032ffd2b65e420c6d2eaecf8aa3762aa64c8  $SP1" | sha256sum -c -
  cabextract -q -d /tmp/mscms -F "amd64_microsoft-windows-icm-base_31bf3856ad364e35_6.1.7601.17514_none_80edefc3a002c386/mscms.dll" "$SP1"
  cp /tmp/mscms/amd64_*/mscms.dll path/to/androidprocmon_WIN64/
  cd path/to/androidprocmon_WIN64 && WINEDLLOVERRIDES="mscms=n,b" wine androidprocmon.exe
  ```


### Mac OSx
Suppose you have installed and configured:
- xCode
- QT (it should work fine with clang or gcc)

Perform next steps:
 1. Create dir to build project and change current dir to created one:
 
 ```shell
 $ cd ~
 
 $ mkdir proj
 
 $ cd proj
 ```
 
 2. Download sources to your project dir and browse to it:
 
 ```shell
 $ git clone https://github.com/coozoo/androidprocmon
 
 $ cd androidprocmon
 ```
 
 3. Try if it's compiling. Open QtCreator
 
 And open androidprocmon.pro
 
 4. Compile. In case of success continue if no try to find what's wrong.
 
 5. open MAC_build_RELEASE.sh and change variables if needed:
 
  - QT_DIR - path to your QT
  - BIN_DIR - folder to build
  
 6. make script executable and run this script
 
 `shell
 
 $ chmod 777 MAC_build_RELEASE.sh
 
 $ ./MAC_build_RELEASE.sh
 
 `
 
 If everything goes fine you will find deployed androidprocmon.app inside working dir.


### Linux
Currently no any release for linux because of different dependencies so it's (suppose I will add some for fedora and debian). But now you need to compile it:

Suppose you have installed QT5 (on fedora you can do that # dnf install qt5*):
 1. Create dir to build project and change current dir to created one:
 
 ```shell
 $ cd ~
 
 $ mkdir proj
 
 $ cd proj
 ```
 
 2. Download sources to your project dir and browse to it:
 
 ```shell
 $ git clone https://github.com/coozoo/androidprocmon
 
 $ cd androidprocmon
 ```
 3. Compile by executing next commands (maybe you need to use qmake if default is qt5):
 
 ```shell
 $ qmake-qt5
 
 $ make
 ```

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

A value a rule cannot find (-1) is drawn as a gap. On a chart: the values under the cursor show the time with milliseconds, a click freezes them, dragging moves the chart, the wheel zooms, a double-click (or "Fit all charts" in the toolbar) brings back following the newest data.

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
   
     <img src="docs/screenshots/processes.png" width="70%"></img>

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
    Every chart can be detached and placed back by double clicking on window header.

   * There is "Range" spinbox. You can set start size in minutes of plot area, as much as more data added it will compress it to fit into plot area. Flow checkbox allow you to left only last data of range, so if range 10 minutes then only last 10 minutes will be on chart.

   * Another possibility it's to save all charts as images by pressing button with floppy icon: a notice at the bottom says where they went (click it to open the folder) and fades by itself
   
   <img src="docs/screenshots/charts.png" width="70%"></img>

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

   <img src="docs/screenshots/cpu.png" width="70%"></img>

   ### Device
   The "Device" tab tells what the device is, read when the tab is opened for a device (again with Refresh):
   * the model, serial, Android and its security patch, the build and its fingerprint, baseband, bootloader, kernel, uptime, encryption;
   * the chip, its cores (switched off ones too) in clusters with their types (Cortex-A53, Samsung M1...) and frequencies, the governor, the GPU and OpenGL ES;
   * memory, swap, battery (level, status, health, temperature, voltage), display (resolution, density, both also as overridden, refresh rate), the network interfaces that are up, the main storage;
   * copy all as text, a single value or line from the right click menu, save as text or JSON into the run's folder.

   <img src="docs/screenshots/device.png" width="70%"></img>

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

   <img src="docs/screenshots/files.png" width="49%"></img> <img src="docs/screenshots/partitions.png" width="49%"></img>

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
   
   <img src="docs/screenshots/logcat.png" width="70%"></img>

## Contributing

Patches are welcome. A few rules of this project that are easy to miss.

### Send pull requests to `slave`, not `main`

`slave` is the integration branch: work is collected there and `main` only ever receives merges
from it. Every push to `main` builds a release, so nothing lands there untested. Branch off
`slave`:

```bash
git remote add upstream https://github.com/coozoo/androidprocmon.git
git fetch upstream
git switch -c my-fix upstream/slave
```

If you already branched off `main`, rebase instead of only switching the base in the GitHub UI,
which would drag `main`'s merge commits into `slave`:

```bash
git rebase --onto upstream/slave upstream/main my-fix
git push --force-with-lease
```

Set the base to `slave` *before* you push. Changing the base afterwards fires a `pull_request`
event of type `edited`, which does not start the build; push once more to start it.

### Build tags

A push to `slave` or a pull request against it builds every platform, kept as workflow artifacts
rather than a release. Tags in the last commit message (or in the PR title or description) build
only some:

| Tag | Builds |
|---|---|
| `[build linux]` | Linux: the AppImage (the .deb is built too) |
| `[build win]` | Windows: the zip and the installer |
| `[build mac]` | the macOS .dmg (same as `[build mac dmg]`) |
| `[build mac zip]` | the macOS .zip |
| `[skip ci]` | nothing |

### It has to build with Qt 6.2

The Linux packages are built on Ubuntu 22.04 with its own Qt 6.2, so that they run on every
system still in use and on all newer ones. Use nothing newer than Qt 6.2's API (for example
`QCheckBox::checkStateChanged` is Qt 6.7: use `toggled`). The code is C++20 (gcc 11 there).

### Don't break the parsers

The output of `top`, `dumpsys` and `adb` differs between Android versions, `top` flavors (old
toolbox, toybox, busybox) and devices, and the parsers handle a lot of those differences. They
are pinned by golden tests: real device output in `tests/fixtures`, the expected results in
`tests/golden` (see [tests/README.md](tests/README.md)).

- A change of parser behaviour shows up as a golden file diff. Regenerate them
  (`APM_UPDATE_GOLDEN=1`) only on purpose, and explain the diff in the pull request.
- A bug fix comes with a test that fails without it.
- The output of your device helps. If the program misreads it, capture what it runs (the
  commands are in the fixture READMEs) and add it to `tests/fixtures`, or attach it to an issue.
  Replace the names of your own apps and your device's serial first.

### One concern per pull request

Please don't bundle build-configuration changes with a fix. In particular leave the release
logging default alone:

```qmake
CONFIG(release, debug|release):DEFINES += QT_NO_DEBUG_OUTPUT
```

For `qDebug()` output while working on something, build in debug mode instead
(`qmake6 CONFIG+=debug`).

### Text and translations

Text in the program and the repository is in American English. New strings go through `tr()`;
update the `.ts` files with Qt 6's lupdate (`lupdate-qt6 -locations none -no-obsolete androidprocmon.pro`, see
[Translations](#translations)). The Ukrainian translation is kept complete: translate your
strings, or say in the PR that you could not.

### Run the tests before submitting

The Tests workflow runs them on every push, but please run them before you submit too:

```bash
mkdir -p build && cd build
qmake6 ../androidprocmon.pro CONFIG+=tests
make check
```

and say in the PR on which platforms you tried the change.

### Keep the PR description in sync

GitHub does not rewrite a pull request's description when you force-push. If you drop or change
part of your work, edit the description too.

### If you are contributing from a fork

- The first pull request of a new contributor waits for a maintainer to approve its workflow
  run. This is normal.
- Pull requests from forks get no repository secrets, so steps that publish can fail for reasons
  that have nothing to do with your patch.
