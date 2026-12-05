/* Author: Yuriy Kuzin
 */
#include "adberror.h"

#include <QCoreApplication>
#include <QRegularExpression>

namespace Adb {

bool Device::isNetwork() const
{
    //"192.168.1.20:5555", or found by mDNS: "adb-R58M12ABCDE-AbCdEf._adb-tls-connect._tcp"
    return serial.contains(':') || serial.contains(QLatin1String("._adb-tls-connect."));
}

QString Device::model() const
{
    static const QRegularExpression modelRe("(?:^|\\s)model:(\\S+)");
    const QRegularExpressionMatch match = modelRe.match(details);
    return match.hasMatch() ? match.captured(1).replace('_', ' ') : QString();
}

QList<Device> parseDevices(const QString &output)
{
    //where adb -l's "key:value" details start (a "no permissions" state has a URL with ':' in it)
    static const QRegularExpression detailsRe("\\s(?=(?:usb|product|model|device|transport_id|features):\\S)");
    QList<Device> devices;
    for (QString line : output.split('\n'))
        {
            line = line.trimmed();
            if (line.isEmpty() || line.startsWith('*') || line.startsWith(QLatin1String("List of devices"))
                    || line.startsWith(QLatin1String("adb ")) || line.startsWith(QLatin1String("adb:"))
                    || line.startsWith(QLatin1String("error:")))
                {
                    continue;
                }
            static const QRegularExpression space("\\s");
            const int gap = line.indexOf(space);
            if (gap <= 0)
                {
                    continue;
                }
            Device device;
            device.serial = line.left(gap);
            QString rest = line.mid(gap).trimmed();
            const QRegularExpressionMatch details = detailsRe.match(rest);
            if (details.hasMatch())
                {
                    device.details = rest.mid(details.capturedStart()).trimmed();
                    rest = rest.left(details.capturedStart()).trimmed();
                }
            device.state = rest;
            if (!device.state.isEmpty())
                {
                    devices << device;
                }
        }
    return devices;
}

bool Error::isDeviceProblem() const
{
    switch (kind)
        {
        case AdbMissing:
        case DaemonFailed:
        case VersionMismatch:
        case Unauthorized:
        case Offline:
        case NoPermissions:
        case MoreThanOne:
        case DeviceNotFound:
        case WrongMode:
        case Timeout:
            return true;
        //every kind listed (no default): a new one is a compiler warning here, not silently "not the device"
        case None:
        case CommandNotFound:
        case PermissionDenied:
        case ConnectFailed:
            return false;
        }
    return false;
}

Error classify(const QString &output)
{
    //adb's own complaints start its line with "adb: " (new) or "error: " (old adb), the shell's
    //with the shell's or the command's name; the lines of a command's normal output are left alone
    struct Rule
    {
        ErrorKind kind;
        QRegularExpression re;
    };
    static const QList<Rule> rules
    {
        {Unauthorized, QRegularExpression("^(?:adb: |error: )device unauthorized", QRegularExpression::MultilineOption)},
        {Offline, QRegularExpression("^(?:adb: |error: )device offline", QRegularExpression::MultilineOption)},
        {NoPermissions, QRegularExpression("^(?:adb: |error: )(?:insufficient permissions for device|no permissions)",
                                           QRegularExpression::MultilineOption)},
        {MoreThanOne, QRegularExpression("^(?:adb: |error: )more than one (?:device|emulator)", QRegularExpression::MultilineOption)},
        {DeviceNotFound, QRegularExpression("^(?:adb: |error: )(?:device '[^']*' not found|device not found|no devices/emulators found|"
                                            "no such device|closed$)", QRegularExpression::MultilineOption)},
        {DaemonFailed, QRegularExpression("^(?:\\* failed to start daemon|(?:adb: |error: )cannot connect to daemon)",
                                          QRegularExpression::MultilineOption)},
        {VersionMismatch, QRegularExpression("^adb server version \\(\\d+\\) doesn't match this client", QRegularExpression::MultilineOption)},
        {ConnectFailed, QRegularExpression("^(?:failed to connect to|cannot connect to|unable to connect to|Failed: |"
                                           "error: protocol fault|error: failed to)", QRegularExpression::MultilineOption)},
        {CommandNotFound, QRegularExpression("^/system/bin/sh: [^:\\n]+: (?:not found|inaccessible or not found)$",
                                             QRegularExpression::MultilineOption)},
        {PermissionDenied, QRegularExpression("^[^\\n]*: Permission denied\\r?$", QRegularExpression::MultilineOption)},
    };
    for (const Rule &rule : rules)
        {
            const QRegularExpressionMatch match = rule.re.match(output);
            if (match.hasMatch())
                {
                    const int start = output.lastIndexOf('\n', match.capturedStart()) + 1;
                    int end = output.indexOf('\n', match.capturedStart());
                    if (end < 0)
                        {
                            end = output.size();
                        }
                    return Error{rule.kind, output.mid(start, end - start).trimmed()};
                }
        }
    return Error();
}

Error fromState(const QString &state)
{
    if (state == QLatin1String("device") || state.isEmpty())
        {
            return Error();
        }
    if (state == QLatin1String("unauthorized") || state == QLatin1String("authorizing"))
        {
            return Error{Unauthorized, state};
        }
    if (state == QLatin1String("offline") || state == QLatin1String("connecting"))
        {
            return Error{Offline, state};
        }
    if (state.startsWith(QLatin1String("no permissions")))
        {
            return Error{NoPermissions, state};
        }
    if (state == QLatin1String("recovery") || state == QLatin1String("sideload") || state == QLatin1String("bootloader")
            || state == QLatin1String("rescue"))
        {
            return Error{WrongMode, state};
        }
    return Error{DeviceNotFound, state};
}

QString describe(const Error &error)
{
    switch (error.kind)
        {
        case None:
            return QString();
        case AdbMissing:
            return QCoreApplication::translate("AdbError", "adb could not be started. Get it with Tools > Get Android platform-tools, or set its path in Settings.");
        case DaemonFailed:
            return QCoreApplication::translate("AdbError", "The adb server could not start. Another adb (an old one, or another program's) may hold port 5037: "
                      "close it, or run \"adb kill-server\".");
        case VersionMismatch:
            return QCoreApplication::translate("AdbError", "Two different adb versions take turns with the server, which makes every command slow. "
                      "Use the same adb everywhere (Settings > adb Path).");
        case Unauthorized:
            return QCoreApplication::translate("AdbError", "The phone has not allowed this computer yet: unlock it and accept \"Allow USB debugging?\".");
        case Offline:
            return QCoreApplication::translate("AdbError", "The device is offline: reconnect the cable, or switch USB debugging off and on.");
        case NoPermissions:
            return QCoreApplication::translate("AdbError", "No permission to open the USB device. On Linux install udev rules for Android "
                      "(the android-udev-rules package) and reconnect it.");
        case MoreThanOne:
            return QCoreApplication::translate("AdbError", "More than one device is connected: choose one in the list.");
        case DeviceNotFound:
            return QCoreApplication::translate("AdbError", "The device is not connected (anymore).");
        case WrongMode:
            return QCoreApplication::translate("AdbError", "The device is in %1 mode: start Android normally to use it.").arg(error.detail);
        case Timeout:
            return QCoreApplication::translate("AdbError", "adb did not answer in time (%1).").arg(error.detail);
        case CommandNotFound:
            return QCoreApplication::translate("AdbError", "This device does not have that command: %1").arg(error.detail);
        case PermissionDenied:
            return QCoreApplication::translate("AdbError", "Android does not allow this without root: %1").arg(error.detail);
        case ConnectFailed:
            return QCoreApplication::translate("AdbError", "Could not connect: %1").arg(error.detail);
        }
    return error.detail;
}

} // namespace Adb
