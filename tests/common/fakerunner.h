/* Fake adb command runner: answers known commands, records every call */
#ifndef FAKERUNNER_H
#define FAKERUNNER_H

#include <QMap>
#include <QStringList>
#include "legacyparsers.h"

struct FakeRunner
{
    QMap<QString, QString> answers;   // exact command -> output, unknown commands return ""
    QStringList calls;

    legacy::CommandRunner runner()
    {
        return [this](const QString &command) {
            calls << command;
            return answers.value(command);
        };
    }
};

#endif // FAKERUNNER_H
