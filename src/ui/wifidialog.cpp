/* Author: Yuriy Kuzin
 */
#include "wifidialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <utility>
#include "adbviewer.h"
#include "wifidebug.h"

namespace {
const int kTcpipPort = 5555;
}

WifiDialog::WifiDialog(adbViewer *adbViewerWidget, QWidget *parent) : QDialog(parent), viewer(adbViewerWidget)
{
    setWindowTitle(tr("Connect over Wi-Fi"));
    setObjectName("wifiDialog");
    resize(620, 640);
    auto *layout = new QVBoxLayout(this);

    //Android 11+: Wireless debugging
    auto *pairing = new QGroupBox(tr("Android 11 and newer: Wireless debugging"));
    auto *pairingLayout = new QVBoxLayout(pairing);
    auto *pairingHelp = new QLabel(tr("On the phone: Developer options > Wireless debugging (on) > \"Pair device with pairing "
                                      "code\". The phone and this computer must be on the same Wi-Fi. Pairing is needed once."));
    pairingHelp->setWordWrap(true);
    pairingLayout->addWidget(pairingHelp);
    auto *pairForm = new QFormLayout();
    pairAddress_lineedit = new QLineEdit();
    pairAddress_lineedit->setObjectName("wifiPairAddressEdit");
    pairAddress_lineedit->setPlaceholderText(tr("192.168.1.20:37099"));
    pairCode_lineedit = new QLineEdit();
    pairCode_lineedit->setObjectName("wifiPairCodeEdit");
    pairCode_lineedit->setPlaceholderText(tr("6 digits"));
    pairCode_lineedit->setMaxLength(6);
    pair_pushbutton = new QPushButton(tr("Pair"));
    pair_pushbutton->setObjectName("wifiPairButton");
    auto *codeRow = new QHBoxLayout();
    codeRow->addWidget(pairCode_lineedit);
    codeRow->addWidget(pair_pushbutton);
    pairForm->addRow(tr("IP address and port:"), pairAddress_lineedit);
    pairForm->addRow(tr("Pairing code:"), codeRow);
    pairingLayout->addLayout(pairForm);
    auto *connectHelp = new QLabel(tr("Then connect to the IP address and port shown on the Wireless debugging screen "
                                      "(another port than for pairing; found by itself after pairing when it can be):"));
    connectHelp->setWordWrap(true);
    pairingLayout->addWidget(connectHelp);
    auto *connectRow = new QHBoxLayout();
    connectAddress_lineedit = new QLineEdit();
    connectAddress_lineedit->setObjectName("wifiConnectAddressEdit");
    connectAddress_lineedit->setPlaceholderText(tr("192.168.1.20:41027"));
    connect_pushbutton = new QPushButton(tr("Connect"));
    connect_pushbutton->setObjectName("wifiConnectButton");
    connectRow->addWidget(connectAddress_lineedit);
    connectRow->addWidget(connect_pushbutton);
    pairingLayout->addLayout(connectRow);
    layout->addWidget(pairing);

    //any Android, from USB
    auto *usb = new QGroupBox(tr("Any Android: switch over from USB"));
    auto *usbLayout = new QVBoxLayout(usb);
    auto *usbHelp = new QLabel(tr("With the phone connected over USB (chosen in the device list) and on Wi-Fi: it is told to "
                                  "listen on port %1, then connected over Wi-Fi, and the cable can go. It listens until it "
                                  "restarts.").arg(kTcpipPort));
    usbHelp->setWordWrap(true);
    usbLayout->addWidget(usbHelp);
    auto *usbRow = new QHBoxLayout();
    usbDevice_label = new QLabel();
    usbDevice_label->setObjectName("wifiUsbDeviceLabel");
    switch_pushbutton = new QPushButton(tr("Switch to Wi-Fi"));
    switch_pushbutton->setObjectName("wifiSwitchButton");
    usbRow->addWidget(usbDevice_label, 1);
    usbRow->addWidget(switch_pushbutton);
    usbLayout->addLayout(usbRow);
    layout->addWidget(usb);

    //connected over the network
    auto *network = new QGroupBox(tr("Connected over the network"));
    auto *networkRow = new QHBoxLayout(network);
    networkDevices_combobox = new QComboBox();
    networkDevices_combobox->setObjectName("wifiNetworkDevicesCombo");
    networkDevices_combobox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    disconnect_pushbutton = new QPushButton(tr("Disconnect"));
    disconnect_pushbutton->setObjectName("wifiDisconnectButton");
    networkRow->addWidget(networkDevices_combobox);
    networkRow->addWidget(disconnect_pushbutton);
    layout->addWidget(network);

    log_plaintextedit = new QPlainTextEdit();
    log_plaintextedit->setObjectName("wifiLog");
    log_plaintextedit->setReadOnly(true);
    log_plaintextedit->setMaximumBlockCount(500);
    layout->addWidget(log_plaintextedit, 1);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(pair_pushbutton, &QPushButton::clicked, this, &WifiDialog::pair);
    connect(pairCode_lineedit, &QLineEdit::returnPressed, this, &WifiDialog::pair);
    connect(connect_pushbutton, &QPushButton::clicked, this, [this]() { connectTo(connectAddress_lineedit->text().trimmed()); });
    connect(connectAddress_lineedit, &QLineEdit::returnPressed, this, [this]() { connectTo(connectAddress_lineedit->text().trimmed()); });
    connect(switch_pushbutton, &QPushButton::clicked, this, &WifiDialog::switchFromUsb);
    connect(disconnect_pushbutton, &QPushButton::clicked, this, &WifiDialog::disconnectDevice);
    connect(viewer, &adbViewer::devicesListed, this, &WifiDialog::updateDevices);
    connect(viewer, &adbViewer::androidDeviceChanged, this, &WifiDialog::updateDevices);
    updateDevices();
}

void WifiDialog::updateDevices()
{
    if (!viewer)
        {
            return;
        }
    const Adb::Device device = viewer->currentDevice();
    const bool usbDevice = device.isUsable() && !device.isNetwork();
    usbDevice_label->setText(usbDevice ? tr("USB: %1 %2").arg(device.serial, device.model())
                             : tr("No phone over USB is chosen in the device list."));
    networkDevices_combobox->clear();
    for (const Adb::Device &listed : viewer->deviceList())
        {
            if (listed.isNetwork())
                {
                    networkDevices_combobox->addItem(listed.serial);
                }
        }
    setBusy(busy);
}

void WifiDialog::setBusy(bool running)
{
    busy = running;
    const Adb::Device device = viewer ? viewer->currentDevice() : Adb::Device();
    pair_pushbutton->setEnabled(!busy);
    connect_pushbutton->setEnabled(!busy);
    switch_pushbutton->setEnabled(!busy && device.isUsable() && !device.isNetwork());
    disconnect_pushbutton->setEnabled(!busy && networkDevices_combobox->count() > 0);
}

void WifiDialog::log(const QString &line)
{
    log_plaintextedit->appendPlainText(line);
}

void WifiDialog::run(const QString &command, std::function<void(const QString &)> done, int timeoutMs)
{
    if (!viewer)
        {
            return;
        }
    setBusy(true);
    log("> adb " + command);
    viewer->adbClient()->executeAsync(command, this, [this, done = std::move(done)](const QString &answer)
    {
        const QString trimmed = answer.trimmed();
        log(trimmed.isEmpty() ? tr("(no answer: it took too long)") : trimmed);
        setBusy(false);
        done(answer);
    }, timeoutMs);
}

void WifiDialog::pair()
{
    const QString address = pairAddress_lineedit->text().trimmed();
    const QString code = pairCode_lineedit->text().trimmed();
    if (busy)
        {
            return;
        }
    if (!WifiDebug::isHostPort(address) || !WifiDebug::isPairingCode(code))
        {
            log(tr("Pairing needs the IP address and port (like 192.168.1.20:37099) and the 6-digit code the phone shows."));
            return;
        }
    run("pair " + address + " " + code, [this, address](const QString &answer)
    {
        const WifiDebug::Result result = WifiDebug::parsePair(answer);
        if (!result.ok)
            {
                log(tr("Pairing failed. Check the code (it changes each time the pairing dialog opens) and that both are on the same Wi-Fi."));
                return;
            }
        log(tr("Paired. Looking for the address to connect to..."));
        //the phone tells it over mDNS; the same host, another port
        connectAddress_lineedit->setText(address.section(':', 0, 0) + ":");
        run("mdns services", [this, address](const QString &services)
        {
            for (const WifiDebug::MdnsService &service : WifiDebug::parseMdnsServices(services))
                {
                    if (service.isConnect() && service.address.section(':', 0, 0) == address.section(':', 0, 0))
                        {
                            connectAddress_lineedit->setText(service.address);
                            connectTo(service.address);
                            return;
                        }
                }
            log(tr("Type the port shown under \"IP address & Port\" on the Wireless debugging screen, then Connect."));
            connectAddress_lineedit->setFocus();
        }, 8000);
    });
}

void WifiDialog::connectTo(const QString &address)
{
    if (busy)
        {
            return;
        }
    if (!WifiDebug::isHostPort(address))
        {
            log(tr("Connect needs the IP address and port, like 192.168.1.20:41027."));
            return;
        }
    run("connect " + address, [this](const QString &answer)
    {
        const WifiDebug::Result result = WifiDebug::parseConnect(answer);
        if (result.ok)
            {
                log(tr("Connected: %1 shows up in the device list.").arg(result.serial));
                if (viewer)
                    {
                        viewer->chooseWhenListed(result.serial);
                    }
            }
        else
            {
                log(tr("Not connected. The phone may have another address or port now, or ask to allow this computer."));
            }
    });
}

void WifiDialog::switchFromUsb()
{
    const Adb::Device device = viewer ? viewer->currentDevice() : Adb::Device();
    if (busy || !device.isUsable() || device.isNetwork())
        {
            return;
        }
    const QString serial = device.serial;
    //the address first: once the phone listens on Wi-Fi its USB adb goes away for a moment
    run("-s " + serial + " shell ip -f inet addr show wlan0", [this, serial](const QString &answer)
    {
        const QString ip = WifiDebug::parseWlanAddress(answer);
        if (ip.isEmpty())
            {
                log(tr("The phone has no Wi-Fi address: is it connected to Wi-Fi?"));
                return;
            }
        log(tr("The phone is %1 on Wi-Fi.").arg(ip));
        run("-s " + serial + " tcpip " + QString::number(kTcpipPort), [this, ip](const QString &tcpip)
        {
            if (!WifiDebug::parseTcpip(tcpip).ok)
                {
                    log(tr("The phone did not switch to Wi-Fi."));
                    return;
                }
            const QString address = ip + ":" + QString::number(kTcpipPort);
            connectAddress_lineedit->setText(address);
            //adbd restarts on the phone: a moment before it listens
            setBusy(true);
            QTimer::singleShot(2000, this, [this, address]()
            {
                setBusy(false);
                connectTo(address);
            });
        });
    });
}

void WifiDialog::disconnectDevice()
{
    const QString serial = networkDevices_combobox->currentText();
    if (busy || serial.isEmpty())
        {
            return;
        }
    run("disconnect " + serial, [this](const QString &answer)
    {
        const WifiDebug::Result result = WifiDebug::parseDisconnect(answer);
        log(result.ok ? tr("Disconnected.") : tr("Not disconnected."));
    });
}
