# androidprocmon: notes for Claude

A Qt 6 desktop program (qmake, C++20) that runs `adb` and the tools on an Android device: logcat,
a console, the process list, top/dumpsys monitors with charts, CPU, system info, file activity.
The project's rules for contributors are in CONTRIBUTING.md; they apply here too. The user manual is docs/manual.md.
The tests are described in tests/README.md.

## Build and test

```bash
mkdir -p build && cd build
qmake6 ../androidprocmon.pro CONFIG+=tests
make -j$(nproc) && make check          # all suites; the UI suite needs Linux (the fake adb is Python)
QT_QPA_PLATFORM=offscreen ./tests-shadow/ui/tst_ui     # one suite on its own
```

- It has to build with **Qt 6.2** (the Linux packages): nothing newer than Qt 6.2's API.
  Where Qt deprecates something whose successor is newer, guard with `QT_VERSION_CHECK`
  (see `EventsFilter` in src/ui/filesview.cpp).
- Golden files are regenerated with `APM_UPDATE_GOLDEN=1` only on purpose; the diff is the
  behaviour change and is explained in the PR. Run the UI suite whole when regenerating its
  goldens (its tests depend on the state the earlier ones leave).
- Translations: `lupdate-qt6 -locations none -no-obsolete androidprocmon.pro`; the uk_UA file is
  kept complete (plural forms too).

## Layout

- `src/core/` — no widgets, built once as `libapmcore` for the tests.
  - `parsers/` — top, dumpsys, logcat, system info, file system parsers. `parsers.cpp` and
    `chartrules.cpp` were moved verbatim from the old code and are pinned by golden tests.
  - `adb/` — `AdbClient` (short commands, `executeAsync`), `AdbStream` (a command that keeps
    running: frames by a marker line, or lines), `DeviceWatcher`, `ConsoleSession`, `shellquote.h`.
  - `monitor/` — the monitors (top, dumpsys, CPU, disk I/O, threads, file activity, process list).
  - `storage/` — app paths, csv logs (`StatsCsv`), chart rules file.
- `src/ui/` — the widgets; `adbViewer` owns the sections, `mainContainer` the tabs and charts.
- `tests/` — a suite per area; `fixtures/` real device output (the SM-G930F, Android 8,
  toybox 0.7.3) and synthetic files, `golden/` expected results, `fakeadb/` the UI tests' adb.

## Things that are easy to break

- **The output contract:** the csv/chart header names (`CPU(User)`, `%CPU`, `#THR`, `RSS`,
  `TOTAL|Pss_Total`...) feed `chart_rules.json` and old csv files. Don't rename them.
- **Device output is untrusted.** Process names (an app names its process as it likes), folder
  names and package names go into the device's shell only through `Shell::quote()` (and
  `Shell::escapeEre()` for `grep -E`); `ProcessActions::asRoot()` quotes for `su -c`. File names
  made from them go through `StatsCsv::fileName()`.
- **No blocking adb calls in the UI** — `AdbClient::executeAsync` with a context object, and a
  generation counter where an answer for an earlier device or request must be dropped.
- **Long-running commands** use `AdbStream`. A loop on the device ends at its next write after
  adb is gone; a watcher that writes nothing for a long time needs a heartbeat (see
  `FileSystem::watchCommand`).
- **Models:** the monitors' tables are capped (`RowCap`, `FileActivityMonitor::maxEvents`);
  updates change cells in place so sorting, selection and scrolling stay.
- **Nested event loops** (`QMenu::exec`, dialogs): copy what you need before them; a refresh
  can delete items meanwhile.
- **Fixtures** are anonymised: replace the serial, MACs, IPs and third-party package names.
- **Toybox 0.7** repeats its first frame forever in batch mode; the top monitor and the process
  list run `top -n 1` once a round there.

## Working with a real device

- Ask before anything that changes the phone (kill, renice, force-stop, files outside
  `/data/local/tmp`) and clean up what a test leaves on it.
- Never run `adb reconnect` or `adb kill-server` on someone's phone: it can drop the device or
  make it unauthorized until the user acts.
