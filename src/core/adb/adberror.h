/* Author: Yuriy Kuzin
 * What adb says: the devices it sees (in every state) and what went wrong, in words with a hint.
 */
#ifndef ADBERROR_H
#define ADBERROR_H

#include <QList>
#include <QString>

namespace Adb {

// One line of "adb devices -l" (or of track-devices).
struct Device
{
    QString serial;
    QString state;       // "device", "unauthorized", "offline", "no permissions (...)", "recovery"...
    QString details;     // "usb:2-1.4 product:heroltexx model:SM_G930F device:herolte transport_id:1"

    bool isUsable() const { return state == QLatin1String("device"); }
    // connected over the network (adb connect, Wi-Fi debugging), not USB
    bool isNetwork() const;
    // "SM G930F" from model:SM_G930F; empty when adb does not tell
    QString model() const;
    bool operator==(const Device &other) const { return serial == other.serial && state == other.state && details == other.details; }
};

// Every device adb lists, whatever its state; adb's own lines (daemon start, version) skipped.
QList<Device> parseDevices(const QString &output);

enum class ErrorKind
{
    None,
    AdbMissing,          // adb not found or not runnable
    DaemonFailed,        // the adb server could not start
    VersionMismatch,     // another adb's server was running (adb restarts it: works, but slowly)
    Unauthorized,        // the phone did not allow this computer (yet)
    Offline,
    NoPermissions,       // the USB device cannot be opened (Linux udev rules)
    MoreThanOne,         // a command without -s while several devices are connected
    DeviceNotFound,      // the device went away
    WrongMode,           // recovery, sideload, bootloader, rescue
    Timeout,
    CommandNotFound,     // the shell command is not on this device
    PermissionDenied,    // Android does not allow it without root
    ConnectFailed,       // adb connect / pair
};

struct Error
{
    ErrorKind kind = ErrorKind::None;
    QString detail;      // adb's own words (the line it was found in), or the state, or the command

    bool isError() const { return kind != ErrorKind::None; }
    // about the device or adb itself (shown in the device's status line), not about one command
    bool isDeviceProblem() const;
    bool operator==(const Error &other) const { return kind == other.kind && detail == other.detail; }
};

// What went wrong in the output of an adb command (stdout and stderr together); None when nothing.
// Exit codes are not enough: "adb connect" fails with 0.
Error classify(const QString &output);
// The problem a device's state means; None for "device".
Error fromState(const QString &state);
// One line for the user: what it is and what to do.
QString describe(const Error &error);

} // namespace Adb

#endif // ADBERROR_H
