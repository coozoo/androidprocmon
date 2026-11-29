/* Author: Yuriy Kuzin
 * System info of the device: one adb shell prints every source (getprop, /proc, dumpsys battery, wm, ip, df),
 * each under a marker line; a parser per source makes a section of named values.
 */
#ifndef SYSTEMINFO_H
#define SYSTEMINFO_H

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QString>

namespace SystemInfo {

//key: English, the same in the json; shown translated (context "SystemInfo")
struct Item
{
    QString key;
    QString value;
};

struct Section
{
    QString title;  //English, as key
    QList<Item> items;
};

//"__APM_INFO__ <source>" before the output of every source
QString marker();
//everything in one adb shell
QString command();
//source name -> its output
QHash<QString, QString> splitSources(const QString &text);

//getprop: "[key]: [value]"
QMap<QString, QString> parseProps(const QString &text);
Section device(const QMap<QString, QString> &props, const QString &kernel, const QString &uptime);
//cpuinfo: the online cores' implementer/part; cores: "0-7", "0-5", "core <n> <min kHz> <max kHz> <governor>" lines
Section cpu(const QMap<QString, QString> &props, const QString &cpuinfo, const QString &cores, const QString &surfaceflinger);
Section memory(const QString &meminfo);
Section battery(const QString &dumpsysBattery);
Section display(const QString &wm, const QString &surfaceflinger);
Section network(const QString &ipAddr);
Section storage(const QString &df);
//all sections of the command's output, empty ones left out
QList<Section> parse(const QString &text);

QString toText(const QList<Section> &sections);
QJsonObject toJson(const QList<Section> &sections);

//"Cortex-A53", "Samsung M1"...; "0x41/0xd99" when unknown
QString coreName(int implementer, int part);
//1536 -> "1.5 MiB"
QString formatKb(double kb);
//seconds -> "16 d 02:22:53"
QString formatUptime(double seconds);

} // namespace SystemInfo

#endif // SYSTEMINFO_H
