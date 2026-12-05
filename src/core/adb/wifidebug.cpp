/* Author: Yuriy Kuzin
 */
#include "wifidebug.h"

#include <QRegularExpression>
#include <QStringList>

namespace {

//adb's first line that says something (not its daemon start notes)
QString firstLine(const QString &output)
{
    for (const QString &line : output.split('\n'))
        {
            const QString trimmed = line.trimmed();
            if (!trimmed.isEmpty() && !trimmed.startsWith('*'))
                {
                    return trimmed;
                }
        }
    return QString();
}

} // namespace

namespace WifiDebug {

Result parsePair(const QString &output)
{
    //"Successfully paired to 192.168.1.20:37099 [guid=adb-R58M12ABCDE-AbCdEf]"
    static const QRegularExpression paired("Successfully paired to (\\S+)");
    Result result;
    result.message = firstLine(output);
    const QRegularExpressionMatch match = paired.match(output);
    result.ok = match.hasMatch();
    return result;
}

Result parseConnect(const QString &output)
{
    //"connected to 192.168.1.20:5555", "already connected to 192.168.1.20:5555";
    //failures: "failed to connect to '...': Connection refused", "cannot connect to ...",
    //"failed to authenticate to ..." (the phone did not allow it)
    static const QRegularExpression connected("^(?:already )?connected to (\\S+)", QRegularExpression::MultilineOption);
    Result result;
    result.message = firstLine(output);
    const QRegularExpressionMatch match = connected.match(output);
    if (match.hasMatch())
        {
            result.ok = true;
            result.serial = match.captured(1);
        }
    return result;
}

Result parseTcpip(const QString &output)
{
    //"restarting in TCP mode port: 5555"
    Result result;
    result.message = firstLine(output);
    result.ok = output.contains(QLatin1String("restarting in TCP mode"));
    return result;
}

Result parseDisconnect(const QString &output)
{
    //"disconnected 192.168.1.20:5555"; "error: no such device '...'"
    static const QRegularExpression disconnected("^disconnected (\\S+)", QRegularExpression::MultilineOption);
    Result result;
    result.message = firstLine(output);
    const QRegularExpressionMatch match = disconnected.match(output);
    if (match.hasMatch())
        {
            result.ok = true;
            result.serial = match.captured(1);
        }
    return result;
}

QString parseWlanAddress(const QString &output)
{
    //"    inet 192.168.1.20/24 brd 192.168.1.255 scope global wlan0" (ip addr),
    //"192.168.1.0/24 dev wlan0  proto kernel  scope link  src 192.168.1.20" (ip route)
    static const QRegularExpression inet("\\binet (\\d+\\.\\d+\\.\\d+\\.\\d+)/");
    static const QRegularExpression src("dev wlan\\d+.*\\bsrc (\\d+\\.\\d+\\.\\d+\\.\\d+)");
    QRegularExpressionMatchIterator it = inet.globalMatch(output);
    while (it.hasNext())
        {
            const QString address = it.next().captured(1);
            if (!address.startsWith(QLatin1String("127.")))
                {
                    return address;
                }
        }
    const QRegularExpressionMatch route = src.match(output);
    return route.hasMatch() ? route.captured(1) : QString();
}

QList<MdnsService> parseMdnsServices(const QString &output)
{
    //"adb-R58M12ABCDE-AbCdEf	_adb-tls-connect._tcp	192.168.1.20:41027"
    static const QRegularExpression spaces("\\s+");
    QList<MdnsService> services;
    for (const QString &line : output.split('\n'))
        {
            const QStringList parts = line.trimmed().split(spaces, Qt::SkipEmptyParts);
            if (parts.size() >= 3 && parts[1].startsWith(QLatin1String("_adb")) && isHostPort(parts[2]))
                {
                    services << MdnsService{parts[0], parts[1], parts[2]};
                }
        }
    return services;
}

bool isHostPort(const QString &text)
{
    static const QRegularExpression hostPort("^[A-Za-z0-9.-]+:(\\d{1,5})$");
    const QRegularExpressionMatch match = hostPort.match(text.trimmed());
    if (!match.hasMatch())
        {
            return false;
        }
    const int port = match.captured(1).toInt();
    return port >= 1 && port <= 65535;
}

bool isPairingCode(const QString &text)
{
    static const QRegularExpression code("^\\d{6}$");
    return code.match(text.trimmed()).hasMatch();
}

} // namespace WifiDebug
