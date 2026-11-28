# Tests

Characterization ("golden") tests for the parsers. They pin what the app does today, bugs
included, so the refactor can't change behaviour by accident.

## Run

```
mkdir -p build && cd build
qmake6 ../androidprocmon.pro CONFIG+=tests
make check
```

or build `tests/tests.pro` alone and run `QT_QPA_PLATFORM=offscreen ./<name>/tst_<name>`.

## Layout

- `fixtures/android8_toybox073/`: real output of a Samsung SM-G930F (Android 8, toybox 0.7.3),
  captured with the exact commands the app runs (see its README.txt)
- `fixtures/synthetic/`: hand-written output for flavors without a device at hand (old toolbox
  top, busybox, Android 10+ meminfo, adb device states). Replace them with real captures when
  possible, keeping the file names
- `golden/`: expected output. Each file is a readable trace: model dumps (`i:` number item,
  `s:` text item), csv/chart lines, and the adb commands the parser asked for
- `common/`: fixture/golden helpers, fake adb runner, the top monitor pipeline as adbViewer runs it
- `apmcore/`: `src/core` built once as a static library

## UI smoke test (Linux)

`tests/ui` runs the whole main container (adb viewer, console, charts) against
`tests/fakeadb/fakeadb.py`, a fake adb that plays a toybox 0.8 device from the fixtures. It pins
the wiring: the adb commands each action sends, the tables, the csv files and the chart values.
Widgets are looked up by `objectName`, so keep the names when moving widgets between classes.

## Golden files

A failing golden test prints the first differing line. If the change is intended:

```
APM_UPDATE_GOLDEN=1 QT_QPA_PLATFORM=offscreen ./<name>/tst_<name>
git diff tests/golden
```

and review the diff like code: it is the behaviour change.

## Known bugs pinned with QEXPECT_FAIL

Each one gets fixed in its own commit. When it is fixed the test turns XPASS (a failure), so
remove the QEXPECT_FAIL and update the golden in the same commit.

| Test | Bug |
|---|---|
| `tst_topdetect::bug_missingBusyboxIsDetectedAsBusybox` | toybox 0.7.x without busybox: "busybox: not found" contains "busybox", so the busybox branch is used and every top command fails (process list empty, monitor headers are the error words, no chart data) |
| `tst_topdetect::bug_staleTopCommandFromPreviousDevice` | topCommand of the previous device survives detection |
| `tst_topproclist::bug_android8RealPathHasNoHeaders` | consequence of the busybox misdetection |
| `tst_adbdevices::bug_unauthorizedDeviceIsHidden` | unauthorized/offline devices are dropped without a hint |
| `tst_logcat::bug_simpleMatchIsNotHtmlEscaped` | log lines go into appendHtml unescaped (`<0>` disappears) |
| `tst_statcsv::bug_columnGrowthJoinsOldRows` | rewriting the csv on column growth joins all old rows into one line |

Pinned in golden files (no separate test yet):

- `%CPU`/`%MEM` (and any decimal) are rounded to whole numbers in the top monitor
- busybox: the csv file is named after the PPID (`"pid"` header match also hits `PPID`)
- old top printing usage for `--version`: no total CPU columns, the CPU chart gets -1 + -1 = -2
- chart `Swapped_Dirty` is always empty (-1) on Android 8+: the column is `SwapPss_Dirty` now
- chart rule sums are done in int (fractions dropped)
- process list: values like `3.9M` become text items (`3993.6`), so sorting by them is textual
- dumpsys: `static QStringList appSummaryHeaders` is shared between calls

In UI code (pinned by the UI smoke test where noted):

- `adbViewer::getandroidVersion()` returns the device serial
- "Refresh devices" toggles the monitors: stopped ones with a filter start (`golden/ui_refresh.txt`),
  and it first asks getprop/top with an empty serial (`-s  shell ...`)
- with "Log" off the charts get -1 for every graph, -2 for the CPU sum (`golden/ui_logoff.txt`)
- dumpsys "Clear" empties the table but keeps the monitor running, top "Clear" stops it
  (`golden/ui_clear.txt`)
- console: the first command after the shell starts is lost (inverted `isOpen()` check in
  `adbExecute::on_executeCommand_pushbutton_clicked`), pinned in `golden/ui_console.txt`
- `adbExecute::eventFilter` calls itself for objects other than the input line (endless recursion
  if it is ever installed on another widget)
