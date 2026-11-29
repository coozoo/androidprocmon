/* Author: Yuriy Kuzin
 * adb over Wi-Fi: what adb pair / connect / tcpip / disconnect / mdns answer, and the phone's address.
 */
#ifndef WIFIDEBUG_H
#define WIFIDEBUG_H

#include <QList>
#include <QString>

// Two ways to adb over Wi-Fi:
// - Android 11+ "Wireless debugging": "adb pair host:port code" once (the pairing port and code
//   the phone shows), then "adb connect host:port" (the port on the Wireless debugging screen);
// - any Android, from USB: "adb -s serial tcpip 5555" makes the phone listen, "adb connect ip:5555".
namespace WifiDebug {

struct Result
{
    bool ok = false;
    QString message;     // adb's words (its first line that says something)
    QString serial;      // what adb calls the device now ("192.168.1.20:5555"), when it says
};

Result parsePair(const QString &output);
Result parseConnect(const QString &output);
Result parseTcpip(const QString &output);
Result parseDisconnect(const QString &output);

// The phone's address on Wi-Fi from "ip -f inet addr show wlan0" (or "ip route"); empty when none.
QString parseWlanAddress(const QString &output);

// "adb mdns services": devices that offer Wireless debugging on this network.
struct MdnsService
{
    QString name;        // "adb-R58M12ABCDE-AbCdEf"
    QString type;        // "_adb-tls-connect._tcp" (connect) or "_adb-tls-pairing._tcp" (pair)
    QString address;     // "192.168.1.20:41027"
    bool isConnect() const { return type.startsWith(QLatin1String("_adb-tls-connect")); }
    bool isPairing() const { return type.startsWith(QLatin1String("_adb-tls-pairing")); }
};
QList<MdnsService> parseMdnsServices(const QString &output);

// "host:port" checked: an IPv4 address or a name, a port 1-65535
bool isHostPort(const QString &text);
// six digits, as the phone shows it
bool isPairingCode(const QString &text);

} // namespace WifiDebug

#endif // WIFIDEBUG_H
