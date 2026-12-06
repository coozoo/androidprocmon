#!/usr/bin/env python3
"""Fake adb for the UI smoke test: answers the app's commands from tests/fixtures.

The device looks like a toybox 0.8 phone (Android 10, SDK 29) so the app takes the toybox branch;
the outputs are the real toybox captures of tests/fixtures/android8_toybox073.

Environment:
  FAKEADB_FIXTURES  tests/fixtures directory
  FAKEADB_LOG       file every invocation is appended to (arguments joined by spaces, as adb does)
  FAKEADB_DEVICES   optional file: when it exists, "adb devices -l" (and track-devices) answer it
  FAKEADB_LOGCAT    optional: the fixture logcat answers (synthetic/logcat_threadtime.txt)
  FAKEADB_PIDOF     optional: what pidof answers for com.example.app (4321; empty: not running)
  FAKEADB_SCREENCAP optional: "broken" makes screencap answer an error instead of a picture
  FAKEADB_SLOW_GETPROP optional: seconds getprop takes to answer (a device that is slow to answer)
  FAKEADB_ACTIONS   optional: how force-stop and "logcat -c" fail: "offline" (adb's answer for a device gone
                    offline), "silent" (adb ends with no answer, as when it is killed after the timeout)
"""
import json
import os
import shlex
import shutil
import struct
import subprocess
import sys
import time
import zlib

FIX = os.environ["FAKEADB_FIXTURES"]
SERIAL = "0123456789abcdef"


def fixture(name):
    with open(os.path.join(FIX, name), encoding="utf-8", newline="") as f:
        return f.read()


def out(text):
    sys.stdout.write(text)
    sys.stdout.flush()


def devices_l():
    path = os.environ.get("FAKEADB_DEVICES", "")
    if path and os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            return f.read()
    return fixture("android8_toybox073/adb_devices_l.txt")


def set_devices(text):
    with open(os.environ["FAKEADB_DEVICES"], "w", encoding="utf-8") as f:
        f.write(text)


def removed_path():
    return os.environ["FAKEADB_LOG"] + ".removed"


def removed():
    """the packages uninstalled so far (dumpsys diskstats keeps naming them, as Android does until it counts again)"""
    if not os.path.exists(removed_path()):
        return set()
    with open(removed_path(), encoding="utf-8") as f:
        return set(f.read().split())


def set_removed(packages):
    with open(removed_path(), "w", encoding="utf-8") as f:
        f.write("".join(p + "\n" for p in sorted(packages)))


def forever():
    while True:
        time.sleep(1)


def png(width, height):
    """a picture of one colour, as screencap -p gives it"""
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    rows = b"".join(b"\x00" + b"\x30\x80\xd0" * width for _ in range(height))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))


def screen_video():
    """the video screenrecord is making (one at a time), next to the call log"""
    return os.environ["FAKEADB_LOG"] + ".mp4"


def storage(path):
    """a device path in the stand-in storage (FAKEADB_STORAGE, a folder of the test machine)"""
    return os.environ["FAKEADB_STORAGE"] + path


def browser_command(cmd):
    """the file browser's own commands: run by a real sh on the stand-in storage, its paths moved into it"""
    script = cmd.split(" shell ", 1)[1].replace("'/", "'" + os.environ["FAKEADB_STORAGE"] + "/")
    sys.stdout.flush()
    result = subprocess.run(["/bin/sh", "-c", script], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    # the device's paths as the device has them
    out(result.stdout.decode().replace(os.environ["FAKEADB_STORAGE"], ""))


def main():
    args = sys.argv[1:]
    cmd = " ".join(args)
    with open(os.environ["FAKEADB_LOG"], "a", encoding="utf-8") as log:
        log.write(cmd + "\n")

    if cmd == "devices":
        out(fixture("android8_toybox073/adb_devices.txt"))
    elif cmd == "devices -l":
        out(devices_l())
    elif args[:1] == ["pair"]:
        if args[2:] == ["123456"]:
            out("Successfully paired to " + args[1] + " [guid=adb-R58M12ABCDE-AbCdEf]\n")
        else:
            out("Failed: Wrong password or connection was dropped.\n")
    elif cmd == "mdns services":
        out("List of discovered mdns services\n"
            "adb-R58M12ABCDE-AbCdEf\t_adb-tls-connect._tcp\t192.168.1.20:41027\n")
    elif args[:1] == ["connect"]:
        if args[1].startswith("192.168.1.20:"):
            # listed from now on, as adb would (the watcher sees the file change)
            set_devices(devices_l().rstrip("\n") + "\n" + args[1] + "      device product:a52qnsxx model:SM_A525F transport_id:9\n\n")
            out("connected to " + args[1] + "\n")
        else:
            out("failed to connect to '" + args[1] + "': Connection refused\n")
    elif args[:1] == ["disconnect"]:
        lines = devices_l().splitlines()
        if any(l.startswith(args[1] + " ") for l in lines):
            set_devices("\n".join(l for l in lines if not l.startswith(args[1] + " ")) + "\n\n")
            out("disconnected " + args[1] + "\n")
        else:
            out("error: no such device '" + args[1] + "'\n")
    elif args[2:] == ["exec-out", "screencap -p"]:
        if os.environ.get("FAKEADB_SCREENCAP") == "broken":
            out("Error: Unable to get the display\n")
        else:
            sys.stdout.buffer.write(png(36, 64))
            sys.stdout.flush()
    elif "shell screenrecord --time-limit " in cmd:
        # recording until Ctrl+C (pkill -INT) or the time is up; the video is there from the start
        video = screen_video()
        with open(video, "wb") as f:
            f.write(b"\x00\x00\x00\x18ftypmp42" + b"\x00" * 64)
        limit = int(cmd.split("--time-limit ")[1].split()[0])
        started = time.time()
        while not os.path.exists(video + ".stop") and time.time() - started < limit:
            time.sleep(0.1)
        if os.path.exists(video + ".stop"):
            os.remove(video + ".stop")
    elif "shell pkill -INT -f " in cmd and "screenrecord" in cmd:
        open(screen_video() + ".stop", "w").close()
    elif args[2:3] == ["pull"] and "/apm_screen_" in args[3]:
        if not os.path.exists(screen_video()):
            out("adb: error: failed to stat remote object '" + args[3] + "': No such file or directory\n")
            sys.exit(1)
        shutil.copyfile(screen_video(), args[4])
        out(args[3] + ": 1 file pulled, 0 skipped.\n")
    elif "shell rm -f '/data/local/tmp/apm_screen_" in cmd:
        if os.path.exists(screen_video()):
            os.remove(screen_video())
    elif "FAKEADB_STORAGE" in os.environ and " shell " in cmd and (
            "__APM_LS__" in cmd or any(c in cmd for c in ("rm -rf -- ", "mv -- ", "mkdir -- "))):
        browser_command(cmd)
    elif args[2:3] == ["pull"] and "FAKEADB_STORAGE" in os.environ:
        src = storage(args[3])
        if not os.path.exists(src):
            out("adb: error: failed to stat remote object '" + args[3] + "': No such file or directory\n")
            sys.exit(1)
        if os.path.isdir(src):
            shutil.copytree(src, args[4], dirs_exist_ok=True)
        else:
            shutil.copyfile(src, args[4])
        out(args[3] + ": 1 file pulled, 0 skipped.\n")
    elif args[2:3] == ["push"] and "FAKEADB_STORAGE" in os.environ:
        shutil.copy(args[3], storage(args[4]))
        out(args[3] + ": 1 file pushed, 0 skipped.\n")
    elif "shell ip -f inet addr show wlan0" in cmd:
        out(fixture("synthetic/ip_addr_wlan0.txt"))
    elif args[2:] == ["tcpip", "5555"]:
        out("restarting in TCP mode port: 5555\n")
    elif args[:1] == ["track-devices"]:
        # adb's protocol: the list's length in 4 hex digits, the list; again on every change
        last = None
        while True:
            lines = [l for l in devices_l().splitlines() if l.strip() and not l.startswith("List of")]
            payload = "".join(l + "\n" for l in lines)
            if payload != last:
                out("%04x" % len(payload.encode()) + payload)
                last = payload
            time.sleep(0.2)
    elif args == ["-s", SERIAL, "shell"]:
        # interactive console: a shell of the test machine stands in (the tests only echo and cd)
        os.chdir("/")
        os.execv("/bin/sh", ["sh"])
    elif "shell ls -1ap" in cmd:
        out("./\n../\n.face/\nAlarms/\nAndroid/\nDCIM/\nDownload/\nnotes.txt\n")
    elif "__APM_FS__" in cmd:
        out(fixture("android8_toybox073/partitions.txt"))
    elif "dumpsys diskstats" in cmd:
        diskstats = fixture("android8_toybox073/dumpsys_diskstats.txt")
        out(diskstats)
        gone = removed()
        if "__APM_PACKAGES__" in cmd:
            # the apps the user installed; one installed after Android last counted the sizes
            user = ["com.example.app1", "com.example.app2", "com.example.fresh"]
            out("__APM_PACKAGES__\n" + "".join("package:" + p + "\n" for p in user if p not in gone))
            if "__APM_ALL_PACKAGES__" in cmd:
                names = json.loads(next(l for l in diskstats.splitlines() if l.startswith("Package Names: "))[len("Package Names: "):])
                out("__APM_ALL_PACKAGES__\n" + "".join("package:" + p + "\n" for p in sorted(set(names + user) - gone)))
    elif args[2:3] == ["install"]:
        # an APK named "older" is an older version than the one installed
        if "older" in os.path.basename(args[-1]) and "-d" not in args:
            out("Performing Streamed Install\nadb: failed to install " + args[-1] + ": Failure [INSTALL_FAILED_VERSION_DOWNGRADE]\n")
            sys.exit(1)
        out("Performing Streamed Install\nSuccess\n")
    elif "pm list packages -s -u; echo __APM_INSTALLED__" in cmd:
        # the system's apps; one uninstalled for the user
        out("package:android\npackage:com.example.bloat\npackage:com.android.systemui\n__APM_INSTALLED__\n"
            "package:android\npackage:com.android.systemui\n")
    elif "shell cmd package install-existing" in cmd:
        package = shlex.split(args[-1])[0]
        set_removed(removed() - {package})
        out("Package " + package + " installed for user: 0\n")
    elif "shell pm uninstall" in cmd:
        set_removed(removed() | {shlex.split(cmd.split(" shell ", 1)[1])[-1]})
        out("Success\n")
    elif "__APM_DISK__" in cmd:
        out(fixture("android8_toybox073/diskstats_rounds.txt"))
        forever()
    elif "__APM_WATCH__" in cmd:
        # the folder watch: the recorded events, then the heartbeat
        out(fixture("android8_toybox073/folder_watch.txt"))
        while True:
            out("__APM_WATCH__\n")
            time.sleep(2)
    elif "__APM_FILES__" in cmd:
        # a process's open files: the recorded rounds of the shell that opens and closes files
        rounds = fixture("android8_toybox073/process_files.txt").split("__APM_FILES__\n")
        for r in rounds[:2]:
            out(r + "__APM_FILES__\n")
            time.sleep(0.3)
        forever()
    elif "__APM_INFO__" in cmd:
        # the Device tab: everything in one go
        out(fixture("android8_toybox073/system_info.txt"))
    elif "__APM_CPU__" in cmd:
        # the CPU monitor's loop: the two recorded rounds, then nothing more (one load reading)
        out(fixture("android8_toybox073/cpu_rounds.txt"))
        forever()
    elif "__APM_THREADS__" in cmd:
        out(fixture("android8_toybox073/threads_system_server.txt"))
        forever()
    elif os.environ.get("FAKEADB_ACTIONS") and ("force-stop" in cmd or "logcat -c" in cmd):
        if os.environ["FAKEADB_ACTIONS"] == "offline":
            out("error: device offline\n")
        sys.exit(1)
    elif "__APM_RC__" in cmd:
        # the process list's menu: another user's process without root, as the SM-G930F answers
        if "kill -" in cmd and " 4076" in cmd and "su " not in cmd:
            out("__APM_RC__ 1\n/system/bin/sh: kill: 4076: Operation not permitted\n")
        elif "su " in cmd:
            out("/system/bin/sh: su: not found\n__APM_RC__ 127\n")
        else:
            out("__APM_RC__ 0\n")
    elif "getprop ro.build.version.release" in cmd:
        time.sleep(float(os.environ.get("FAKEADB_SLOW_GETPROP", "0")))
        out("10\n")
    elif "getprop ro.build.version.sdk" in cmd:
        time.sleep(float(os.environ.get("FAKEADB_SLOW_GETPROP", "0")))
        out("29\n")
    elif "top --version" in cmd:
        out("toybox 0.8.0-android\n")
    elif "pidof" in cmd:
        # the device's sh takes the quotes off the name
        app = shlex.split(args[args.index("pidof") + 1])[0]
        running = {"com.example.app": "4321\n"}
        # the app as a test has it now (started again with another pid, not running: empty)
        if "FAKEADB_PIDOF" in os.environ:
            running["com.example.app"] = os.environ["FAKEADB_PIDOF"].replace(",", "\n")
        out(running.get(app, ""))
    elif "logcat" in cmd:
        out(fixture(os.environ.get("FAKEADB_LOGCAT", "synthetic/logcat_threadtime.txt")))
        # a busy device: the log keeps coming, a chunk every 0.2 s
        for _ in range(int(os.environ.get("FAKEADB_LOGCAT_CHUNKS", "0"))):
            time.sleep(0.2)
            out(fixture("synthetic/logcat_threadtime.txt") * 20)
        forever()
    elif "dumpsys meminfo" in cmd:
        app = shlex.split(args[-1])[0]
        if app == "com.android.systemui":
            out(fixture("android8_toybox073/dumpsys_systemui.txt"))
        else:
            out("No process found for: " + app + "\n")
    elif "/task|wc -l" in cmd:
        out("61\n")
    elif "while true" in cmd and "__APM_FRAME__" in cmd:
        # the process list's auto-update: the two recorded rounds, again and again
        frames = fixture("android8_toybox073/toybox_proclist_stream.txt").split("__APM_FRAME__\r\n")
        while True:
            for frame in frames:
                if frame:
                    out(frame + "__APM_FRAME__\r\n")
                    time.sleep(0.3)
    elif "top" in cmd and "--line-buffered" in cmd:
        chunks = [json.loads(l) for l in fixture("android8_toybox073/toybox_stream_systemui.chunks").splitlines() if l]
        while True:
            for chunk in chunks:
                out(chunk)
                time.sleep(0.3)
    elif "top" in cmd and "-n 1" in cmd and "grep -i pid" in cmd:
        out(fixture("android8_toybox073/toybox_header.txt"))
    elif "top" in cmd and "-n 1" in cmd and "grep user" in cmd:
        out(fixture("android8_toybox073/toybox_totalcpu.txt"))
    elif "top" in cmd and "-n 1" in cmd:
        out(fixture("android8_toybox073/toybox_proclist.txt"))
    else:
        sys.stderr.write("fakeadb: unknown command: " + cmd + "\n")
        sys.exit(1)


if __name__ == "__main__":
    main()
