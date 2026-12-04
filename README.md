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

To compile it yourself (Windows, macOS, Linux), see [Building from source](docs/installation.md).

## What it does

* **Logcat**: coloured by level, filters by level, tag and app (followed across restarts, crashes highlighted), search, regexp filters.
* **Console**: shell commands on the device in tabs, with history, path completion and snippets.
* **Processes**: the process list as a task manager (threads, open files, signals, priority, force-stop).
* **Monitors**: CPU and memory of one or several processes from top and dumpsys meminfo, CPU load, frequency and temperature of each core, live charts, csv logs.
* **Device**: system information, screenshots and screen recording.
* **Files**: file activity of a folder or a process, partitions, disk I/O, the apps (install, uninstall, restore), a file browser with copying both ways.
* **Devices** over USB or Wi-Fi, with what to do when one can't be used.

## Documentation

* [User manual](docs/manual.md): [configuration](docs/manual.md#configuration) and [how to use it](docs/manual.md#how-to-use-it), tab by tab.
* [Building from source](docs/installation.md).
* [Contributing](CONTRIBUTING.md) and the [tests](tests/README.md).

## How to use it

Moved to the [user manual](docs/manual.md#how-to-use-it).

## Contributing

Patches are welcome: the rules are in [CONTRIBUTING.md](CONTRIBUTING.md).
