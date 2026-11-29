/* WifiDebug: what adb pair / connect / tcpip / disconnect / mdns answer, the phone's Wi-Fi address */
#include <QTest>
#include "testutil.h"
#include "wifidebug.h"

class TestWifiDebug : public QObject
{
    Q_OBJECT
private slots:
    void answers()
    {
        using namespace WifiDebug;
        // real (adb 37, this machine)
        QVERIFY(!parseConnect("failed to connect to '127.0.0.1:1': Connection refused\n").ok);
        QCOMPARE(parseConnect("failed to connect to '127.0.0.1:1': Connection refused\n").message,
                 QString("failed to connect to '127.0.0.1:1': Connection refused"));
        QVERIFY(!parsePair("error: protocol fault (couldn't read status message): Success\n").ok);
        QVERIFY(!parseDisconnect("error: no such device '1.2.3.4:5555'\n").ok);
        // as adb prints them
        Result connected = parseConnect("* daemon started successfully\nconnected to 192.168.1.20:5555\n");
        QVERIFY(connected.ok);
        QCOMPARE(connected.serial, QString("192.168.1.20:5555"));
        QCOMPARE(connected.message, QString("connected to 192.168.1.20:5555"));
        QVERIFY(parseConnect("already connected to 192.168.1.20:5555\n").ok);
        QVERIFY(!parseConnect("failed to authenticate to 192.168.1.20:5555\n").ok);
        QVERIFY(!parseConnect("cannot connect to 192.168.1.20:5555: No route to host (113)\n").ok);
        QVERIFY(!parseConnect("").ok);   // timed out
        QVERIFY(parsePair("Successfully paired to 192.168.1.20:37099 [guid=adb-R58M12ABCDE-AbCdEf]\n").ok);
        QVERIFY(!parsePair("Failed: Wrong password or connection was dropped.\n").ok);
        QVERIFY(parseTcpip("restarting in TCP mode port: 5555\n").ok);
        QVERIFY(!parseTcpip("adb: device offline\n").ok);
        Result disconnected = parseDisconnect("disconnected 192.168.1.20:5555\n");
        QVERIFY(disconnected.ok);
        QCOMPARE(disconnected.serial, QString("192.168.1.20:5555"));
    }

    void address()
    {
        // the SM-G930F's layout (address made up)
        QCOMPARE(WifiDebug::parseWlanAddress(testutil::fixture("synthetic/ip_addr_wlan0.txt")), QString("192.168.1.20"));
        // ip route's layout (real, address made up)
        QCOMPARE(WifiDebug::parseWlanAddress("192.168.1.0/24 dev wlan0  proto kernel  scope link  src 192.168.1.20 \n"),
                 QString("192.168.1.20"));
        // no Wi-Fi
        QCOMPARE(WifiDebug::parseWlanAddress("Device \"wlan0\" does not exist.\n"), QString());
        QCOMPARE(WifiDebug::parseWlanAddress("    inet 127.0.0.1/8 scope host lo\n"), QString());
    }

    void mdns()
    {
        // real, nothing on this network
        QVERIFY(WifiDebug::parseMdnsServices("List of discovered mdns services\n\n").isEmpty());
        const auto services = WifiDebug::parseMdnsServices(
            "List of discovered mdns services\n"
            "adb-R58M12ABCDE-AbCdEf\t_adb-tls-pairing._tcp\t192.168.1.20:37099\n"
            "adb-R58M12ABCDE-AbCdEf\t_adb-tls-connect._tcp\t192.168.1.20:41027\n");
        QCOMPARE(services.size(), 2);
        QVERIFY(services[0].isPairing());
        QVERIFY(services[1].isConnect());
        QCOMPARE(services[1].address, QString("192.168.1.20:41027"));
        QCOMPARE(services[1].name, QString("adb-R58M12ABCDE-AbCdEf"));
    }

    void input()
    {
        QVERIFY(WifiDebug::isHostPort("192.168.1.20:5555"));
        QVERIFY(WifiDebug::isHostPort(" phone.local:41027 "));
        QVERIFY(!WifiDebug::isHostPort("192.168.1.20"));
        QVERIFY(!WifiDebug::isHostPort("192.168.1.20:"));
        QVERIFY(!WifiDebug::isHostPort("192.168.1.20:70000"));
        QVERIFY(!WifiDebug::isHostPort("192.168.1.20:5555; reboot"));
        QVERIFY(WifiDebug::isPairingCode("123456"));
        QVERIFY(!WifiDebug::isPairingCode("12345"));
        QVERIFY(!WifiDebug::isPairingCode("12345a"));
    }
};

QTEST_GUILESS_MAIN(TestWifiDebug)
#include "tst_wifidebug.moc"
