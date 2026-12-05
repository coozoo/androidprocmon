/* Author: Yuriy Kuzin
 */
#include "systeminfo.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QRegularExpression>
#include <QStringList>
#include <algorithm>
#include <cmath>

//the keys and titles are English (json); QT_TRANSLATE_NOOP: lupdate collects them for the view, which shows them translated

namespace SystemInfo {

namespace {
void add(Section &section, const char *key, const QString &value)
{
    if (!value.trimmed().isEmpty())
        {
            section.items.append({QString::fromLatin1(key), value.trimmed()});
        }
}

//"Key: value" lines (meminfo, dumpsys battery): the key as written, trimmed
QMap<QString, QString> colonPairs(const QString &text)
{
    QMap<QString, QString> pairs;
    for (const QString &line : text.split('\n'))
        {
            const int colon = int(line.indexOf(':'));
            if (colon > 0)
                {
                    const QString key = line.left(colon).trimmed();
                    if (!pairs.contains(key))
                        {
                            pairs.insert(key, line.mid(colon + 1).trimmed());
                        }
                }
        }
    return pairs;
}

//"0-3,6" -> 0,1,2,3,6
QList<int> cpuList(const QString &text)
{
    QList<int> list;
    for (const QString &part : text.trimmed().split(',', Qt::SkipEmptyParts))
        {
            const QStringList range = part.split('-');
            bool ok = false, ok2 = false;
            const int from = range[0].toInt(&ok);
            const int to = range.size() > 1 ? range[1].toInt(&ok2) : from;
            if (ok && (range.size() == 1 || ok2))
                {
                    for (int i = from; i <= to; ++i)
                        {
                            list << i;
                        }
                }
        }
    return list;
}

QString mhz(qint64 kHz)
{
    return QString::number(qRound(kHz / 1000.0));
}

//df's size: kB as a number, or toolbox's "24.8G"
double sizeKb(const QString &text)
{
    bool ok = false;
    const double number = text.toDouble(&ok);
    if (ok)
        {
            return number;
        }
    static const QRegularExpression unit("^([0-9.]+)([KMGT])$");
    const QRegularExpressionMatch match = unit.match(text);
    if (!match.hasMatch())
        {
            return -1;
        }
    const double value = match.captured(1).toDouble();
    const int power = QString("KMGT").indexOf(match.captured(2));
    return value * std::pow(1024.0, power);
}
}

QString marker()
{
    return "__APM_INFO__";
}

QString command()
{
    return QString("m() { echo \"%1 $1\"; }; m props; getprop; m kernel; cat /proc/version; m uptime; cat /proc/uptime; "
                   "m cpuinfo; cat /proc/cpuinfo; m cores; cat /sys/devices/system/cpu/possible /sys/devices/system/cpu/online; "
                   "for c in /sys/devices/system/cpu/cpu[0-9]*; do echo \"core ${c##*cpu} $(cat $c/cpufreq/cpuinfo_min_freq 2>/dev/null || echo -) "
                   "$(cat $c/cpufreq/cpuinfo_max_freq 2>/dev/null || echo -) $(cat $c/cpufreq/scaling_governor 2>/dev/null || echo -)\"; done; "
                   "m meminfo; cat /proc/meminfo; m battery; dumpsys battery; m display; wm size; wm density; "
                   "m surfaceflinger; dumpsys SurfaceFlinger 2>/dev/null | grep -m2 -E 'refresh-rate|GLES:'; "
                   "m network; ip addr; m storage; df -k; m end")
        .arg(marker());
}

QHash<QString, QString> splitSources(const QString &text)
{
    QHash<QString, QString> sources;
    QString current;
    QStringList lines;
    const auto flush = [&]()
    {
        if (!current.isEmpty())
            {
                sources.insert(current, lines.join('\n'));
            }
        lines.clear();
    };
    for (QString line : text.split('\n'))
        {
            if (line.endsWith('\r'))
                {
                    line.chop(1);
                }
            if (line.startsWith(marker() + " "))
                {
                    flush();
                    current = line.mid(marker().size() + 1).trimmed();
                    continue;
                }
            lines << line;
        }
    flush();
    return sources;
}

QMap<QString, QString> parseProps(const QString &text)
{
    QMap<QString, QString> props;
    static const QRegularExpression prop("^\\[([^\\]]+)\\]: \\[(.*)\\]$");
    for (const QString &line : text.split('\n'))
        {
            const QRegularExpressionMatch match = prop.match(line.trimmed());
            if (match.hasMatch())
                {
                    props.insert(match.captured(1), match.captured(2));
                }
        }
    return props;
}

Section device(const QMap<QString, QString> &props, const QString &kernel, const QString &uptime)
{
    Section section{QT_TRANSLATE_NOOP("SystemInfo", "Device"), {}};
    const QString manufacturer = props.value("ro.product.manufacturer");
    const QString model = props.value("ro.product.model");
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Model"), model.startsWith(manufacturer, Qt::CaseInsensitive) ? model : manufacturer + " " + model);
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Device"), props.value("ro.product.device")
                                  + (props.value("ro.product.name").isEmpty() || props.value("ro.product.name") == props.value("ro.product.device")
                                         ? QString()
                                         : " (" + props.value("ro.product.name") + ")"));
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Brand"), props.value("ro.product.brand"));
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Serial"), props.value("ro.serialno", props.value("ro.boot.serialno")));
    const QString release = props.value("ro.build.version.release");
    const QString sdk = props.value("ro.build.version.sdk");
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Android"), release.isEmpty() ? QString() : release + (sdk.isEmpty() ? QString() : " (SDK " + sdk + ")"));
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Security patch"), props.value("ro.build.version.security_patch"));
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Build"), props.value("ro.build.display.id"));
    const QString type = props.value("ro.build.type");
    const QString tags = props.value("ro.build.tags");
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Build type"), type + (tags.isEmpty() ? QString() : ", " + tags));
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Fingerprint"), props.value("ro.build.fingerprint"));
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Baseband"), props.value("gsm.version.baseband").section(',', 0, 0));
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Bootloader"), props.value("ro.bootloader"));
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "ABIs"), props.value("ro.product.cpu.abilist").replace(',', ", "));
    //"Linux version 3.18.91-14843133-QB54791442 (dpi@SWDH2810) (gcc ...) #1 SMP PREEMPT Fri Aug 5 ..."
    static const QRegularExpression version("Linux version (\\S+)");
    const QRegularExpressionMatch match = version.match(kernel);
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Kernel"), match.hasMatch() ? match.captured(1) : kernel.simplified());
    bool ok = false;
    const double up = uptime.simplified().section(' ', 0, 0).toDouble(&ok);
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Uptime"), ok ? formatUptime(up) : QString());
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Treble"), props.contains("ro.treble.enabled") ? (props.value("ro.treble.enabled") == "true" ? "yes" : "no") : QString());
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Encryption"), props.value("ro.crypto.type").isEmpty() ? props.value("ro.crypto.state")
                                                                         : props.value("ro.crypto.state") + " (" + props.value("ro.crypto.type") + ")");
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Verified boot"), props.value("ro.boot.verifiedbootstate"));
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Time zone"), props.value("persist.sys.timezone"));
    return section;
}

QString coreName(int implementer, int part)
{
    static const QHash<int, QString> arm{
        {0xd01, "Cortex-A32"}, {0xd02, "Cortex-A34"}, {0xd03, "Cortex-A53"}, {0xd04, "Cortex-A35"}, {0xd05, "Cortex-A55"},
        {0xd06, "Cortex-A65"}, {0xd07, "Cortex-A57"}, {0xd08, "Cortex-A72"}, {0xd09, "Cortex-A73"}, {0xd0a, "Cortex-A75"},
        {0xd0b, "Cortex-A76"}, {0xd0c, "Neoverse-N1"}, {0xd0d, "Cortex-A77"}, {0xd0e, "Cortex-A76AE"}, {0xd41, "Cortex-A78"},
        {0xd44, "Cortex-X1"}, {0xd46, "Cortex-A510"}, {0xd47, "Cortex-A710"}, {0xd48, "Cortex-X2"}, {0xd4b, "Cortex-A78C"},
        {0xd4d, "Cortex-A715"}, {0xd4e, "Cortex-X3"}, {0xd80, "Cortex-A520"}, {0xd81, "Cortex-A720"}, {0xd82, "Cortex-X4"},
        {0xd85, "Cortex-X925"}, {0xd87, "Cortex-A725"}, {0xc05, "Cortex-A5"}, {0xc07, "Cortex-A7"}, {0xc08, "Cortex-A8"},
        {0xc09, "Cortex-A9"}, {0xc0d, "Cortex-A12"}, {0xc0f, "Cortex-A15"}, {0xc0e, "Cortex-A17"}};
    static const QHash<int, QString> qualcomm{{0x800, "Kryo 2xx Gold"}, {0x801, "Kryo 2xx Silver"}, {0x802, "Kryo 3xx Gold"},
                                              {0x803, "Kryo 3xx Silver"}, {0x804, "Kryo 4xx Gold"}, {0x805, "Kryo 4xx Silver"},
                                              {0x205, "Kryo"}, {0x211, "Kryo"}, {0x06f, "Krait"}};
    static const QHash<int, QString> samsung{{0x001, "Samsung M1"}, {0x002, "Samsung M3"}, {0x003, "Samsung M4"},
                                             {0x004, "Samsung M5"}};
    const QHash<int, QString> *names = implementer == 0x41 ? &arm : implementer == 0x51 ? &qualcomm : implementer == 0x53 ? &samsung : nullptr;
    if (names && names->contains(part))
        {
            return names->value(part);
        }
    return QString("0x%1/0x%2").arg(implementer, 2, 16, QChar('0')).arg(part, 3, 16, QChar('0'));
}

Section cpu(const QMap<QString, QString> &props, const QString &cpuinfo, const QString &cores, const QString &surfaceflinger)
{
    Section section{QT_TRANSLATE_NOOP("SystemInfo", "CPU"), {}};
    //the chip: Android 12+ names it, older ones give the platform / hardware
    const QString soc = (props.value("ro.soc.manufacturer") + " " + props.value("ro.soc.model")).trimmed();
    QString hardware;
    for (const QString &line : cpuinfo.split('\n'))
        {
            if (line.startsWith("Hardware"))
                {
                    hardware = line.section(':', 1).trimmed();
                }
        }
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Chip"), !soc.isEmpty() ? soc : (!hardware.isEmpty() ? hardware : props.value("ro.hardware")));
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Platform"), props.value("ro.board.platform"));

    //the online cores' type from cpuinfo; by core number (the clusters go in core order without the core list)
    QMap<int, QString> typeOf;
    QString features;
    int processor = -1, implementer = -1;
    const auto take = [](const QString &line) { return line.section(':', 1).trimmed(); };
    for (const QString &line : cpuinfo.split('\n'))
        {
            if (line.startsWith("processor"))
                {
                    processor = take(line).toInt();
                }
            else if (line.startsWith("CPU implementer"))
                {
                    implementer = take(line).toInt(nullptr, 16);
                }
            else if (line.startsWith("CPU part") && processor >= 0)
                {
                    typeOf.insert(processor, coreName(implementer, take(line).toInt(nullptr, 16)));
                }
            else if (line.startsWith("Features") && features.isEmpty())
                {
                    features = take(line);
                }
        }
    //possible, online, then a line per core
    const QStringList lines = cores.split('\n', Qt::SkipEmptyParts);
    const QList<int> possible = lines.size() > 0 ? cpuList(lines[0]) : QList<int>();
    const QList<int> online = lines.size() > 1 ? cpuList(lines[1]) : QList<int>();
    QHash<int, QStringList> freq;
    QStringList governors;
    for (const QString &line : lines)
        {
            const QStringList parts = line.simplified().split(' ');
            if (parts.size() >= 5 && parts[0] == "core")
                {
                    freq.insert(parts[1].toInt(), parts.mid(2, 3));
                    if (parts[4] != "-" && !governors.contains(parts[4]))
                        {
                            governors << parts[4];
                        }
                }
        }
    if (!possible.isEmpty())
        {
            add(section, QT_TRANSLATE_NOOP("SystemInfo", "Cores"), online.size() == possible.size() || online.isEmpty()
                                         ? QString::number(possible.size())
                                         : QString("%1 (%2 online)").arg(possible.size()).arg(online.size()));
        }
    //clusters: the same type and range, in core order; offline cores have neither
    QStringList clusters;
    QString last;
    int count = 0;
    const auto flush = [&]()
    {
        if (count > 0)
            {
                clusters << QString("%1× %2").arg(count).arg(last);
            }
    };
    const QList<int> all = possible.isEmpty() ? typeOf.keys() : possible;
    for (int index : all)
        {
            const QStringList range = freq.value(index);
            QString describe;
            if (!typeOf.contains(index) && (range.isEmpty() || range[1] == "-"))
                {
                    describe = QCoreApplication::translate("SystemInfo", "offline");
                }
            else
                {
                    describe = typeOf.value(index, QCoreApplication::translate("SystemInfo", "core"));
                    if (range.size() >= 2 && range[0] != "-" && range[1] != "-")
                        {
                            describe += QString(" %1–%2 MHz").arg(mhz(range[0].toLongLong()), mhz(range[1].toLongLong()));
                        }
                }
            if (describe != last)
                {
                    flush();
                    last = describe;
                    count = 0;
                }
            count++;
        }
    flush();
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Clusters"), clusters.join(", "));
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Governor"), governors.join(", "));
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "ABIs"), props.value("ro.product.cpu.abilist").replace(',', ", "));
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Features"), features);
    //"GLES: ARM, Mali-T880, OpenGL ES 3.2 v1.r22p0..."
    for (const QString &line : surfaceflinger.split('\n'))
        {
            if (line.trimmed().startsWith("GLES:"))
                {
                    const QStringList parts = line.section(':', 1).split(',');
                    add(section, QT_TRANSLATE_NOOP("SystemInfo", "GPU"), parts.size() >= 2 ? parts[0].trimmed() + " " + parts[1].trimmed() : line.section(':', 1));
                    static const QRegularExpression gles("OpenGL ES ([0-9.]+)");
                    const QRegularExpressionMatch match = gles.match(line);
                    if (match.hasMatch())
                        {
                            add(section, QT_TRANSLATE_NOOP("SystemInfo", "OpenGL ES"), match.captured(1));
                        }
                }
        }
    if (!section.items.isEmpty() && std::none_of(section.items.cbegin(), section.items.cend(), [](const Item &item) { return item.key == "OpenGL ES"; }))
        {
            //196610 = 3.2
            bool ok = false;
            const int version = props.value("ro.opengles.version").toInt(&ok);
            add(section, QT_TRANSLATE_NOOP("SystemInfo", "OpenGL ES"), ok && version > 0 ? QString("%1.%2").arg(version >> 16).arg(version & 0xffff) : QString());
        }
    return section;
}

Section memory(const QString &meminfo)
{
    Section section{QT_TRANSLATE_NOOP("SystemInfo", "Memory"), {}};
    const QMap<QString, QString> pairs = colonPairs(meminfo);
    const auto kb = [&pairs](const QString &key) -> double
    {
        bool ok = false;
        const double value = pairs.value(key).section(' ', 0, 0).toDouble(&ok);
        return ok ? value : -1;
    };
    const double total = kb("MemTotal"), available = kb("MemAvailable"), free = kb("MemFree");
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Total"), total >= 0 ? formatKb(total) : QString());
    if (total > 0 && available >= 0)
        {
            add(section, QT_TRANSLATE_NOOP("SystemInfo", "Used"), QString("%1 (%2%)").arg(formatKb(total - available)).arg(qRound(100 * (total - available) / total)));
        }
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Available"), available >= 0 ? formatKb(available) : QString());
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Free"), free >= 0 ? formatKb(free) : QString());
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Cached"), kb("Cached") >= 0 ? formatKb(kb("Cached")) : QString());
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Buffers"), kb("Buffers") >= 0 ? formatKb(kb("Buffers")) : QString());
    const double swap = kb("SwapTotal"), swapFree = kb("SwapFree");
    if (swap > 0)
        {
            add(section, QT_TRANSLATE_NOOP("SystemInfo", "Swap"), QString("%1 used of %2").arg(formatKb(swap - qMax(0.0, swapFree)), formatKb(swap)));
        }
    return section;
}

Section battery(const QString &dumpsysBattery)
{
    Section section{QT_TRANSLATE_NOOP("SystemInfo", "Battery"), {}};
    const QMap<QString, QString> pairs = colonPairs(dumpsysBattery);
    bool ok = false, scaleOk = false;
    const int level = pairs.value("level").toInt(&ok);
    const int scale = pairs.value("scale").toInt(&scaleOk);
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Level"), ok ? QString("%1%").arg(scaleOk && scale > 0 ? qRound(100.0 * level / scale) : level) : QString());
    static const QStringList statuses{"", "unknown", "charging", "discharging", "not charging", "full"};
    const int status = pairs.value("status").toInt(&ok);
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Status"), ok && status > 0 && status < statuses.size() ? statuses[status] : pairs.value("status"));
    static const QStringList healths{"", "unknown", "good", "overheat", "dead", "over voltage", "failure", "cold"};
    const int health = pairs.value("health").toInt(&ok);
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Health"), ok && health > 0 && health < healths.size() ? healths[health] : pairs.value("health"));
    QStringList plugged;
    for (const QString &power : {QString("AC"), QString("USB"), QString("Wireless"), QString("Dock")})
        {
            if (pairs.value(power + " powered") == "true")
                {
                    plugged << power;
                }
        }
    if (pairs.contains("AC powered"))
        {
            add(section, QT_TRANSLATE_NOOP("SystemInfo", "Plugged"), plugged.isEmpty() ? QString("no") : plugged.join(", "));
        }
    const int temperature = pairs.value("temperature").toInt(&ok);
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Temperature"), ok ? QString("%1 °C").arg(temperature / 10.0, 0, 'f', 1) : QString());
    const int voltage = pairs.value("voltage").toInt(&ok);
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Voltage"), ok && voltage > 0 ? QString("%1 V").arg(voltage >= 100 ? voltage / 1000.0 : voltage, 0, 'f', 3) : QString());
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Technology"), pairs.value("technology"));
    const qint64 counter = pairs.value("Charge counter").toLongLong(&ok);
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Charge"), ok && counter > 0 ? QString("%1 mAh").arg(qRound(counter / 1000.0)) : QString());
    return section;
}

Section display(const QString &wm, const QString &surfaceflinger)
{
    Section section{QT_TRANSLATE_NOOP("SystemInfo", "Display"), {}};
    const QMap<QString, QString> pairs = colonPairs(wm);
    const QString physicalSize = pairs.value("Physical size");
    const QString overrideSize = pairs.value("Override size");
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Resolution"), overrideSize.isEmpty() ? physicalSize : overrideSize + " (" + QCoreApplication::translate("SystemInfo", "physical %1").arg(physicalSize) + ")");
    const QString physicalDensity = pairs.value("Physical density");
    const QString overrideDensity = pairs.value("Override density");
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Density"), overrideDensity.isEmpty()
                                   ? (physicalDensity.isEmpty() ? QString() : physicalDensity + " dpi")
                                   : overrideDensity + " dpi (" + QCoreApplication::translate("SystemInfo", "physical %1").arg(physicalDensity) + ")");
    //"refresh-rate              : 59.000002 fps"
    static const QRegularExpression refresh("refresh-rate\\s*:\\s*([0-9.]+)");
    const QRegularExpressionMatch match = refresh.match(surfaceflinger);
    add(section, QT_TRANSLATE_NOOP("SystemInfo", "Refresh rate"), match.hasMatch() ? QString("%1 Hz").arg(qRound(match.captured(1).toDouble())) : QString());
    return section;
}

Section network(const QString &ipAddr)
{
    Section section{QT_TRANSLATE_NOOP("SystemInfo", "Network"), {}};
    //"14: wlan0: <BROADCAST,MULTICAST,UP,LOWER_UP> ... state UP"; addresses below it
    static const QRegularExpression head("^\\d+:\\s+([^:@\\s]+)[^:]*:\\s+<([^>]*)>.*?(?:state (\\S+))?");
    QString name, mac;
    QStringList addresses;
    bool up = false;
    const auto flush = [&]()
    {
        if (!name.isEmpty() && name != "lo" && up && !addresses.isEmpty())
            {
                section.items.append({name, addresses.join(", ") + (mac.isEmpty() ? QString() : "; MAC " + mac)});
            }
        addresses.clear();
        mac.clear();
    };
    for (const QString &line : ipAddr.split('\n'))
        {
            const QRegularExpressionMatch match = head.match(line);
            if (match.hasMatch())
                {
                    flush();
                    name = match.captured(1);
                    up = match.captured(2).split(',').contains("UP");
                    continue;
                }
            const QStringList parts = line.simplified().split(' ');
            if (parts.size() >= 2 && (parts[0] == "inet" || parts[0] == "inet6"))
                {
                    addresses << parts[1];
                }
            else if (parts.size() >= 2 && parts[0] == "link/ether")
                {
                    mac = parts[1];
                }
        }
    flush();
    return section;
}

Section storage(const QString &df)
{
    Section section{QT_TRANSLATE_NOOP("SystemInfo", "Storage"), {}};
    //the mounts people mean by "storage"; everything else is for the file system tab
    static const QRegularExpression wanted("^(/data|/system|/|/vendor|/product|/cache|/storage/emulated|/sdcard|/storage/[0-9A-F]{4}-[0-9A-F]{4}|/mnt/media_rw/.+)$");
    QStringList seen;
    for (const QString &line : df.split('\n'))
        {
            const QStringList parts = line.simplified().split(' ');
            if (parts.size() < 4 || parts[0] == "Filesystem")
                {
                    continue;
                }
            //toybox: Filesystem 1K-blocks Used Available Use% Mounted-on; toolbox: Filesystem Size Used Free Blksize
            const bool toybox = parts.size() >= 6;
            const QString mount = toybox ? parts[5] : parts[0];
            if (!wanted.match(mount).hasMatch() || seen.contains(mount))
                {
                    continue;
                }
            const double size = sizeKb(parts[1]);
            const double used = sizeKb(parts[2]);
            const double free = sizeKb(parts[3]);
            if (size <= 0 || used < 0 || free < 0)
                {
                    continue;
                }
            seen << mount;
            section.items.append({mount, QCoreApplication::translate("SystemInfo", "%1 used of %2 (%3%), %4 free")
                                             .arg(formatKb(used), formatKb(size))
                                             .arg(qRound(100 * used / size))
                                             .arg(formatKb(free))});
        }
    //"/" is the system only when it has no mount of its own (system-as-root); else it is the ramdisk
    if (seen.contains("/system"))
        {
            section.items.erase(std::remove_if(section.items.begin(), section.items.end(), [](const Item &item) { return item.key == "/"; }),
                                section.items.end());
        }
    return section;
}

QList<Section> parse(const QString &text)
{
    const QHash<QString, QString> sources = splitSources(text);
    const QMap<QString, QString> props = parseProps(sources.value("props"));
    QList<Section> sections{device(props, sources.value("kernel"), sources.value("uptime")),
                            cpu(props, sources.value("cpuinfo"), sources.value("cores"), sources.value("surfaceflinger")),
                            memory(sources.value("meminfo")),
                            battery(sources.value("battery")),
                            display(sources.value("display"), sources.value("surfaceflinger")),
                            network(sources.value("network")),
                            storage(sources.value("storage"))};
    sections.erase(std::remove_if(sections.begin(), sections.end(), [](const Section &section) { return section.items.isEmpty(); }), sections.end());
    return sections;
}

QString toText(const QList<Section> &sections)
{
    QStringList lines;
    for (const Section &section : sections)
        {
            lines << QCoreApplication::translate("SystemInfo", section.title.toLatin1().constData());
            for (const Item &item : section.items)
                {
                    lines << "  " + QCoreApplication::translate("SystemInfo", item.key.toLatin1().constData()) + ": " + item.value;
                }
            lines << QString();
        }
    return lines.join('\n');
}

QJsonObject toJson(const QList<Section> &sections)
{
    QJsonObject json;
    for (const Section &section : sections)
        {
            QJsonObject items;
            for (const Item &item : section.items)
                {
                    items.insert(item.key, item.value);
                }
            json.insert(section.title, items);
        }
    return json;
}

QString formatKb(double kb)
{
    const QStringList units{"kB", "MiB", "GiB", "TiB"};
    int unit = 0;
    double value = kb;
    while (value >= 1024 && unit < units.size() - 1)
        {
            value /= 1024;
            unit++;
        }
    return QString::number(value, 'f', unit == 0 || value >= 100 ? 0 : 1) + " " + units[unit];
}

QString formatUptime(double seconds)
{
    const qint64 total = qint64(seconds);
    const qint64 days = total / 86400;
    const QString time = QString("%1:%2:%3").arg((total % 86400) / 3600, 2, 10, QChar('0')).arg((total % 3600) / 60, 2, 10, QChar('0')).arg(total % 60, 2, 10, QChar('0'));
    return days > 0 ? QString("%1 d %2").arg(days).arg(time) : time;
}

} // namespace SystemInfo
