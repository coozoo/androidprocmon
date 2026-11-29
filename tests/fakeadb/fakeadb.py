#!/usr/bin/env python3
"""Fake adb for the UI smoke test: answers the app's commands from tests/fixtures.

The device looks like a toybox 0.8 phone (Android 10, SDK 29) so the app takes the toybox branch;
the outputs are the real toybox captures of tests/fixtures/android8_toybox073.

Environment:
  FAKEADB_FIXTURES  tests/fixtures directory
  FAKEADB_LOG       file every invocation is appended to (arguments joined by spaces, as adb does)
  FAKEADB_DEVICES   optional file: when it exists, "adb devices -l" (and track-devices) answer it
"""
import json
import os
import sys
import time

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


def forever():
    while True:
        time.sleep(1)


def main():
    args = sys.argv[1:]
    cmd = " ".join(args)
    with open(os.environ["FAKEADB_LOG"], "a", encoding="utf-8") as log:
        log.write(cmd + "\n")

    if cmd == "devices":
        out(fixture("android8_toybox073/adb_devices.txt"))
    elif cmd == "devices -l":
        out(devices_l())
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
        # interactive console: one answer per line written to stdin
        for line in sys.stdin:
            out("ran: " + line.strip() + "\n")
    elif "getprop ro.build.version.release" in cmd:
        out("10\n")
    elif "getprop ro.build.version.sdk" in cmd:
        out("29\n")
    elif "top --version" in cmd:
        out("toybox 0.8.0-android\n")
    elif "logcat" in cmd:
        out(fixture("synthetic/logcat_threadtime.txt"))
        forever()
    elif "dumpsys meminfo" in cmd:
        app = args[-1]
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
