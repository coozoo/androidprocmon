# Contributing to androidprocmon

Patches are welcome. A few rules of this project that are easy to miss.

## Send pull requests to `slave`, not `main`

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

## Build tags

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

## It has to build with Qt 6.2

The Linux packages are built on Ubuntu 22.04 with its own Qt 6.2, so that they run on every
system still in use and on all newer ones. Use nothing newer than Qt 6.2's API (for example
`QCheckBox::checkStateChanged` is Qt 6.7: use `toggled`). The code is C++20 (gcc 11 there).

## Don't break the parsers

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

## One concern per pull request

Please don't bundle build-configuration changes with a fix. In particular leave the release
logging default alone:

```qmake
CONFIG(release, debug|release):DEFINES += QT_NO_DEBUG_OUTPUT
```

For `qDebug()` output while working on something, build in debug mode instead
(`qmake6 CONFIG+=debug`).

Log through the categories in `src/core/adb/apmlog.h` (`apm.adb`, `apm.monitor`...), not
`std::cout` or `QTextStream(stdout)`: `qCInfo` for what is sent to the device (shown in release
too), `qCDebug` for every round's output, `qCWarning` for what failed. A user turns them off
with `QT_LOGGING_RULES`, e.g. `QT_LOGGING_RULES="apm.*.info=false"`.

## Text and translations

Text in the program and the repository is in American English. New strings go through `tr()`;
update the `.ts` files with Qt 6's lupdate (`lupdate-qt6 -locations none -no-obsolete androidprocmon.pro`, see
[Translations](docs/manual.md#translations)). The Ukrainian translation is kept complete: translate your
strings, or say in the PR that you could not.

## Run the tests before submitting

The Tests workflow runs them on every push, but please run them before you submit too:

```bash
mkdir -p build && cd build
qmake6 ../androidprocmon.pro CONFIG+=tests
make check
```

and say in the PR on which platforms you tried the change.

## Keep the PR description in sync

GitHub does not rewrite a pull request's description when you force-push. If you drop or change
part of your work, edit the description too.

## If you are contributing from a fork

- The first pull request of a new contributor waits for a maintainer to approve its workflow
  run. This is normal.
- Pull requests from forks get no repository secrets, so steps that publish can fail for reasons
  that have nothing to do with your patch.
