/* Author: Yuriy Kuzin
 * The selected device and how its top is run, shared by the sections that run commands on it.
 */
#ifndef DEVICESESSION_H
#define DEVICESESSION_H

#include <QString>
#include <QStringList>

struct DeviceSession
{
    //serial of the device selected in the device list
    QString serial;
    //top flavor as detected (parsers::detectTop): its version output and the command to run it
    QString topVersion;
    QString topCommand;

    //to handle over empty policy for an old android I need to know what policy need to be expected,
    //in android 7 "unk" and "er" where added I can't imagine what their purposes
    // at least from android 10 few more added and they're listed here https://android.googlesource.com/platform/system/core/+/android-n-iot-release-polk-at1/libcutils/sched_policy.cpp
    QStringList policyList = QString("bg,fg,aa,as,ta,rt,rs,unk,error,er").split(",");
};

#endif // DEVICESESSION_H
