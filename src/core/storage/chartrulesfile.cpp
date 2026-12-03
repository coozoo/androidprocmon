/* Author: Yuriy Kuzin
 */
#include "chartrulesfile.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

namespace {

QByteArray readAll(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        {
            *error = file.errorString();
            return QByteArray();
        }
    return file.readAll();
}

//both rule sets out of the file's text; false (and why) when it is not usable
bool parse(const QByteArray &text, ChartRulesFile::Rules *rules, QString *error)
{
    QJsonParseError e;
    const QJsonDocument doc = QJsonDocument::fromJson(text, &e);
    if (e.error != QJsonParseError::NoError)
        {
            *error = QCoreApplication::translate("ChartRulesFile", "%1 at character %2").arg(e.errorString()).arg(e.offset);
            return false;
        }
    const QJsonObject root = doc.object();
    if (!root.value("toprules").isObject() && !root.value("dumpsysrules").isObject())
        {
            *error = QCoreApplication::translate("ChartRulesFile", "neither \"toprules\" nor \"dumpsysrules\" in it");
            return false;
        }
    rules->top = QJsonDocument::fromVariant(root.value("toprules").toObject().toVariantMap()).toJson(QJsonDocument::Compact);
    rules->dumpsys = QJsonDocument::fromVariant(root.value("dumpsysrules").toObject().toVariantMap()).toJson(QJsonDocument::Compact);
    return true;
}

} // namespace

namespace ChartRulesFile {

QString overrideName()
{
    return QStringLiteral("force_chart_rules.json");
}

Rules load(const QString &configDir, const QString &bundledPath)
{
    Rules rules;
    const QString overridePath = configDir + "/" + overrideName();
    if (QFileInfo::exists(overridePath))
        {
            QString error;
            const QByteArray text = readAll(overridePath, &error);
            if (error.isEmpty() && parse(text, &rules, &error))
                {
                    rules.source = overridePath;
                    return rules;
                }
            rules.warning = QCoreApplication::translate("ChartRulesFile", "%1 is not used (%2): the built-in chart rules are.")
                            .arg(overridePath, error);
        }
    QString error;
    if (parse(readAll(bundledPath, &error), &rules, &error))
        {
            rules.source = bundledPath;
        }
    return rules;
}

static bool isEarlierBundled(QByteArray text)
{
    //the built-in rules of earlier versions (sha256 without '\r'): their copies were never edited
    static const QByteArrayList earlier = {
        "ab23f5ca9b68eb61f18570034f3c210715eb104611e25a932c19cfef7fbc6546",   //0.8 ... 0.95
        "ef8bc9ed654175b8e20a60e0582a9b93c0c630f9de758cd5657610ec27a01033",   //0.7 and older
    };
    text.replace('\r', QByteArray());
    return earlier.contains(QCryptographicHash::hash(text, QCryptographicHash::Sha256).toHex());
}

QString migrate(const QString &configDir, const QString &bundledPath)
{
    const QString old = configDir + "/chart_rules.json";
    if (!QFileInfo::exists(old))
        {
            return QString();
        }
    QString error;
    const QByteArray oldText = readAll(old, &error);
    const QByteArray bundledText = readAll(bundledPath, &error);
    if (oldText == bundledText || isEarlierBundled(oldText))
        {
            QFile::remove(old);
            return QStringLiteral("removed %1: the built-in chart rules are used").arg(old);
        }
    const QString overridePath = configDir + "/" + overrideName();
    if (QFileInfo::exists(overridePath))
        {
            //the user has one already: the old copy stays as it is, unused
            return QString();
        }
    QFile::rename(old, overridePath);
    return QStringLiteral("kept the changed %1 as %2").arg(old, overridePath);
}

} // namespace ChartRulesFile
