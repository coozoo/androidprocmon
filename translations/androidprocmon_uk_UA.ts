<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="uk_UA">
<context>
    <name>AdbError</name>
    <message>
        <source>adb could not be started. Get it with Tools &gt; Get Android platform-tools, or set its path in Settings.</source>
        <translation>Не вдалося запустити adb. Отримайте його через Інструменти &gt; Отримати Android platform-tools або вкажіть шлях у Налаштуваннях.</translation>
    </message>
    <message>
        <source>The adb server could not start. Another adb (an old one, or another program&apos;s) may hold port 5037: close it, or run &quot;adb kill-server&quot;.</source>
        <translation>Сервер adb не запустився. Можливо, інший adb (старий або іншої програми) тримає порт 5037: закрийте його або виконайте &quot;adb kill-server&quot;.</translation>
    </message>
    <message>
        <source>Two different adb versions take turns with the server, which makes every command slow. Use the same adb everywhere (Settings &gt; adb Path).</source>
        <translation>Дві різні версії adb по черзі перезапускають сервер, тому кожна команда повільна. Використовуйте всюди той самий adb (Налаштування &gt; Шлях до adb).</translation>
    </message>
    <message>
        <source>The phone has not allowed this computer yet: unlock it and accept &quot;Allow USB debugging?&quot;.</source>
        <translation>Телефон ще не дозволив цей комп&apos;ютер: розблокуйте його і підтвердьте &quot;Дозволити налагодження USB?&quot;.</translation>
    </message>
    <message>
        <source>The device is offline: reconnect the cable, or switch USB debugging off and on.</source>
        <translation>Пристрій не на зв&apos;язку: перепід&apos;єднайте кабель або вимкніть і ввімкніть налагодження USB.</translation>
    </message>
    <message>
        <source>No permission to open the USB device. On Linux install udev rules for Android (the android-udev-rules package) and reconnect it.</source>
        <translation>Немає дозволу відкрити USB-пристрій. У Linux встановіть правила udev для Android (пакет android-udev-rules) і перепід&apos;єднайте його.</translation>
    </message>
    <message>
        <source>More than one device is connected: choose one in the list.</source>
        <translation>Під&apos;єднано більше одного пристрою: виберіть один у списку.</translation>
    </message>
    <message>
        <source>The device is not connected (anymore).</source>
        <translation>Пристрій не під&apos;єднано (вже).</translation>
    </message>
    <message>
        <source>The device is in %1 mode: start Android normally to use it.</source>
        <translation>Пристрій у режимі %1: запустіть Android звичайним чином, щоб ним користуватися.</translation>
    </message>
    <message>
        <source>adb did not answer in time (%1).</source>
        <translation>adb не відповів вчасно (%1).</translation>
    </message>
    <message>
        <source>This device does not have that command: %1</source>
        <translation>На цьому пристрої немає такої команди: %1</translation>
    </message>
    <message>
        <source>Android does not allow this without root: %1</source>
        <translation>Android не дозволяє цього без root: %1</translation>
    </message>
    <message>
        <source>Could not connect: %1</source>
        <translation>Не вдалося під&apos;єднатися: %1</translation>
    </message>
</context>
<context>
    <name>AdbStream</name>
    <message>
        <source>adb ended (exit code %1)</source>
        <translation>adb завершився (код виходу %1)</translation>
    </message>
    <message>
        <source>adb did not start: %1</source>
        <translation>adb не запустився: %1</translation>
    </message>
</context>
<context>
    <name>AppActions</name>
    <message>
        <source>A newer version of the app is installed.</source>
        <translation>Встановлено новішу версію застосунку.</translation>
    </message>
    <message>
        <source>The installed app is signed with another key: uninstall it first (its data goes with it).</source>
        <translation>Встановлений застосунок підписано іншим ключем: спершу видаліть його (його дані теж зникнуть).</translation>
    </message>
    <message>
        <source>The app is installed already.</source>
        <translation>Застосунок уже встановлено.</translation>
    </message>
    <message>
        <source>Not enough free space on the device.</source>
        <translation>На пристрої недостатньо вільного місця.</translation>
    </message>
    <message>
        <source>The app needs a newer Android.</source>
        <translation>Застосунку потрібен новіший Android.</translation>
    </message>
    <message>
        <source>The app is built for another processor (ABI).</source>
        <translation>Застосунок зібрано для іншого процесора (ABI).</translation>
    </message>
    <message>
        <source>A test-only build (android:testOnly): it installs only with adb install -t.</source>
        <translation>Тестова збірка (android:testOnly): встановлюється лише через adb install -t.</translation>
    </message>
    <message>
        <source>The phone refused: allow installing over USB in its developer options (Xiaomi: &quot;Install via USB&quot;), or confirm on the screen.</source>
        <translation>Телефон відмовив: дозвольте встановлення через USB у параметрах розробника (Xiaomi: «Install via USB») або підтвердьте на екрані.</translation>
    </message>
    <message>
        <source>Play Protect (or another verifier) refused the app.</source>
        <translation>Play Protect (або інший перевіряльник) не пропустив застосунок.</translation>
    </message>
    <message>
        <source>The APK is not signed.</source>
        <translation>APK не підписано.</translation>
    </message>
    <message>
        <source>Not an APK.</source>
        <translation>Це не APK.</translation>
    </message>
    <message>
        <source>The APK is damaged or incomplete.</source>
        <translation>APK пошкоджений або неповний.</translation>
    </message>
    <message>
        <source>The app comes in several APKs (splits): this is only one of them.</source>
        <translation>Застосунок складається з кількох APK (splits): це лише один із них.</translation>
    </message>
    <message>
        <source>adb ended with code %1</source>
        <translation>adb завершився з кодом %1</translation>
    </message>
</context>
<context>
    <name>AppInstaller</name>
    <message>
        <source>adb did not start: %1</source>
        <translation>adb не запустився: %1</translation>
    </message>
</context>
<context>
    <name>ChartRulesFile</name>
    <message>
        <source>%1 at character %2</source>
        <translation>%1 на символі %2</translation>
    </message>
    <message>
        <source>neither &quot;toprules&quot; nor &quot;dumpsysrules&quot; in it</source>
        <translation>у ньому немає ні &quot;toprules&quot;, ні &quot;dumpsysrules&quot;</translation>
    </message>
    <message>
        <source>%1 is not used (%2): the built-in chart rules are.</source>
        <translation>%1 не використано (%2): використано вбудовані правила графіків.</translation>
    </message>
</context>
<context>
    <name>ConsoleSession</name>
    <message>
        <source>adb ended</source>
        <translation>adb завершився</translation>
    </message>
    <message>
        <source>adb did not start: %1</source>
        <translation>adb не запустився: %1</translation>
    </message>
    <message>
        <source>su is not on this device (it is not rooted)</source>
        <translation>su на цьому пристрої немає (він без root)</translation>
    </message>
    <message>
        <source>su was refused: %1</source>
        <translation>su відмовлено: %1</translation>
    </message>
</context>
<context>
    <name>ConsoleTab</name>
    <message>
        <source>Command (Up/Down: history, Ctrl+R: search it, Tab: paths, Ctrl+C: stop, Ctrl+L: clear)</source>
        <translation>Команда (Вгору/Вниз: історія, Ctrl+R: пошук у ній, Tab: шляхи, Ctrl+C: зупинити, Ctrl+L: очистити)</translation>
    </message>
    <message>
        <source>Execute</source>
        <translation>Виконати</translation>
    </message>
    <message>
        <source>Execute on device</source>
        <translation>Виконати на пристрої</translation>
    </message>
    <message>
        <source>Stop the running command (Ctrl+C): the shell starts again in the same folder</source>
        <translation>Зупинити команду (Ctrl+C): оболонка запуститься знову в тій самій теці</translation>
    </message>
    <message>
        <source>^C (the shell started again in %1)</source>
        <translation>^C (оболонку запущено знову в %1)</translation>
    </message>
    <message>
        <source>(exit code %1)</source>
        <translation>(код виходу %1)</translation>
    </message>
    <message>
        <source>####### Trying to get root privileges #######</source>
        <translation>####### Спроба отримати права root #######</translation>
    </message>
    <message>
        <source>####### Root left #######</source>
        <translation>####### Вихід з root #######</translation>
    </message>
</context>
<context>
    <name>CpuMonitor</name>
    <message>
        <source>Core</source>
        <translation>Ядро</translation>
    </message>
    <message>
        <source>Online</source>
        <translation>Увімкнене</translation>
    </message>
    <message>
        <source>Load %</source>
        <translation>Навантаження %</translation>
    </message>
    <message>
        <source>User %</source>
        <translation>Користувач %</translation>
    </message>
    <message>
        <source>System %</source>
        <translation>Система %</translation>
    </message>
    <message>
        <source>IO wait %</source>
        <translation>Очікування вводу-виводу %</translation>
    </message>
    <message>
        <source>MHz</source>
        <translation>МГц</translation>
    </message>
    <message>
        <source>Min MHz</source>
        <translation>Мін. МГц</translation>
    </message>
    <message>
        <source>Max MHz</source>
        <translation>Макс. МГц</translation>
    </message>
    <message>
        <source>Governor</source>
        <translation>Регулятор</translation>
    </message>
    <message>
        <source>Sensor</source>
        <translation>Датчик</translation>
    </message>
    <message>
        <source>°C</source>
        <translation>°C</translation>
    </message>
    <message>
        <source>All</source>
        <translation>Усі</translation>
    </message>
    <message>
        <source>yes</source>
        <translation>так</translation>
    </message>
    <message>
        <source>no</source>
        <translation>ні</translation>
    </message>
</context>
<context>
    <name>CpuMonitorView</name>
    <message>
        <source>Start</source>
        <translation>Старт</translation>
    </message>
    <message>
        <source>Read the load, frequency and temperatures of the device&apos;s CPU</source>
        <translation>Читати навантаження, частоту і температури процесора пристрою</translation>
    </message>
    <message>
        <source> s</source>
        <translation> с</translation>
    </message>
    <message>
        <source>How often</source>
        <translation>Як часто</translation>
    </message>
    <message>
        <source>Log</source>
        <translation>Журнал</translation>
    </message>
    <message>
        <source>Write cpu.csv into this run&apos;s data folder</source>
        <translation>Писати cpu.csv у теку даних цього запуску</translation>
    </message>
    <message>
        <source>Open the folder of the csv files</source>
        <translation>Відкрити теку csv-файлів</translation>
    </message>
    <message>
        <source>Temperatures: none readable (most devices need root for them)</source>
        <translation>Температури: жодної не прочитати (більшості пристроїв для них потрібен root)</translation>
    </message>
    <message>
        <source>Stop</source>
        <translation>Стоп</translation>
    </message>
    <message>
        <source>Stopped: %1</source>
        <translation>Зупинено: %1</translation>
    </message>
</context>
<context>
    <name>DiskIoMonitor</name>
    <message>
        <source>Disk</source>
        <translation>Диск</translation>
    </message>
    <message>
        <source>Read kB/s</source>
        <translation>Читання кБ/с</translation>
    </message>
    <message>
        <source>Write kB/s</source>
        <translation>Запис кБ/с</translation>
    </message>
    <message>
        <source>Reads/s</source>
        <translation>Читань/с</translation>
    </message>
    <message>
        <source>Writes/s</source>
        <translation>Записів/с</translation>
    </message>
    <message>
        <source>Busy %</source>
        <translation>Зайнятість %</translation>
    </message>
    <message>
        <source>Read since boot</source>
        <translation>Прочитано від завантаження</translation>
    </message>
    <message>
        <source>Written since boot</source>
        <translation>Записано від завантаження</translation>
    </message>
</context>
<context>
    <name>DumpsysMonitorView</name>
    <message>
        <source>Clear</source>
        <translation>Очистити</translation>
    </message>
    <message>
        <source>Start</source>
        <translation>Старт</translation>
    </message>
    <message>
        <source>Enter app name</source>
        <translation>Введіть назву застосунку</translation>
    </message>
    <message>
        <source>Log</source>
        <translation>Лог</translation>
    </message>
    <message>
        <source>Enable/disable writing to file</source>
        <translation>Включити/виключити запис до файлу</translation>
    </message>
    <message>
        <source>Open the folder of the csv files</source>
        <translation>Відкрити теку з файлами csv</translation>
    </message>
    <message>
        <source>Timeout</source>
        <translation>Інтервал</translation>
    </message>
    <message>
        <source>Stop</source>
        <translation>Зупинити</translation>
    </message>
</context>
<context>
    <name>FileActivityMonitor</name>
    <message>
        <source>Time</source>
        <translation>Час</translation>
    </message>
    <message>
        <source>Event</source>
        <translation>Подія</translation>
    </message>
    <message>
        <source>Path</source>
        <translation>Шлях</translation>
    </message>
    <message>
        <source>PID</source>
        <translation>PID</translation>
    </message>
    <message>
        <source>FD</source>
        <translation>FD</translation>
    </message>
    <message>
        <source>File</source>
        <translation>Файл</translation>
    </message>
    <message>
        <source>No such folder (or not readable: root may be needed)</source>
        <translation>Немає такої теки (або її не прочитати: може знадобитися root)</translation>
    </message>
    <message numerus="yes">
        <source>Watching %n folder(s) as %1 (run-as)</source>
        <translation>
            <numerusform>Відстежується %n тека від імені %1 (run-as)</numerusform>
            <numerusform>Відстежуються %n теки від імені %1 (run-as)</numerusform>
            <numerusform>Відстежується %n тек від імені %1 (run-as)</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Watching %n folder(s)</source>
        <translation>
            <numerusform>Відстежується %n тека</numerusform>
            <numerusform>Відстежуються %n теки</numerusform>
            <numerusform>Відстежується %n тек</numerusform>
        </translation>
    </message>
    <message>
        <source>as %1 (run-as)</source>
        <translation>від імені %1 (run-as)</translation>
    </message>
    <message>
        <source>(another user&apos;s process: root is needed)</source>
        <translation>(процес іншого користувача: потрібен root)</translation>
    </message>
    <message>
        <source>(the app is not debuggable: root is needed)</source>
        <translation>(застосунок не debuggable: потрібен root)</translation>
    </message>
    <message>
        <source>%1: reads %2 (from storage %3), writes %4 (to storage %5)</source>
        <translation>%1: читає %2 (зі сховища %3), пише %4 (у сховище %5)</translation>
    </message>
    <message>
        <source>%1: read %2, written %3 since it started</source>
        <translation>%1: прочитано %2, записано %3 від запуску</translation>
    </message>
    <message>
        <source>No process with that name (it starts to be watched when it runs)</source>
        <translation>Немає процесу з такою назвою (відстеження почнеться, коли він запуститься)</translation>
    </message>
</context>
<context>
    <name>FileBrowserView</name>
    <message>
        <source>The folder above (Backspace)</source>
        <translation>Тека вище (Backspace)</translation>
    </message>
    <message>
        <source>Read the folder again (F5)</source>
        <translation>Прочитати теку ще раз (F5)</translation>
    </message>
    <message>
        <source>Shared storage; the arrow: other places</source>
        <translation>Спільне сховище; стрілка: інші місця</translation>
    </message>
    <message>
        <source>Shared storage</source>
        <translation>Спільне сховище</translation>
    </message>
    <message>
        <source>Downloads</source>
        <translation>Завантаження</translation>
    </message>
    <message>
        <source>Camera</source>
        <translation>Камера</translation>
    </message>
    <message>
        <source>Temporary (adb&apos;s own)</source>
        <translation>Тимчасова (власна тека adb)</translation>
    </message>
    <message>
        <source>Root of the device</source>
        <translation>Корінь пристрою</translation>
    </message>
    <message>
        <source>The folder on the device; type one and press Enter</source>
        <translation>Тека на пристрої; введіть шлях і натисніть Enter</translation>
    </message>
    <message>
        <source>Root</source>
        <translation>Root</translation>
    </message>
    <message>
        <source>Read and change everything as root (su; a rooted device).
Without it an app&apos;s own folder (/data/data/&lt;package&gt;) is read as the app when it is debuggable.</source>
        <translation>Читати й змінювати все як root (su; пристрій з root).
Без нього власна тека застосунку (/data/data/&lt;package&gt;) читається від його імені, якщо він debuggable.</translation>
    </message>
    <message>
        <source>Pull...</source>
        <translation>На комп&apos;ютер...</translation>
    </message>
    <message>
        <source>Copy the chosen files and folders to the computer</source>
        <translation>Скопіювати вибрані файли й теки на комп&apos;ютер</translation>
    </message>
    <message>
        <source>Push...</source>
        <translation>На пристрій...</translation>
    </message>
    <message>
        <source>Copy files of the computer into this folder (or drop them on the list)</source>
        <translation>Скопіювати файли з комп&apos;ютера в цю теку (або перетягніть їх на список)</translation>
    </message>
    <message>
        <source>New folder here</source>
        <translation>Нова тека тут</translation>
    </message>
    <message>
        <source>Stop copying (what is copied stays)</source>
        <translation>Зупинити копіювання (скопійоване лишається)</translation>
    </message>
    <message>
        <source>Name</source>
        <translation>Назва</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>Розмір</translation>
    </message>
    <message>
        <source>Modified</source>
        <translation>Змінено</translation>
    </message>
    <message>
        <source>Permissions</source>
        <translation>Права</translation>
    </message>
    <message>
        <source>Owner</source>
        <translation>Власник</translation>
    </message>
    <message>
        <source>adb push writes as the shell: push into /sdcard or /data/local/tmp, then move it in the console</source>
        <translation>adb push пише від імені shell: надішліть у /sdcard або /data/local/tmp, а потім перемістіть у консолі</translation>
    </message>
    <message>
        <source>No device</source>
        <translation>Немає пристрою</translation>
    </message>
    <message>
        <source>Reading %1...</source>
        <translation>Читання %1...</translation>
    </message>
    <message>
        <source> (the app is not debuggable: root is needed)</source>
        <translation> (застосунок не debuggable: потрібен root)</translation>
    </message>
    <message>
        <source>Can&apos;t open %1: %2</source>
        <translation>Не вдається відкрити %1: %2</translation>
    </message>
    <message numerus="yes">
        <source>%n item(s)</source>
        <translation>
            <numerusform>%n елемент</numerusform>
            <numerusform>%n елементи</numerusform>
            <numerusform>%n елементів</numerusform>
        </translation>
    </message>
    <message>
        <source>, read as %1 (run-as)</source>
        <translation>, прочитано від імені %1 (run-as)</translation>
    </message>
    <message>
        <source>, read as root</source>
        <translation>, прочитано як root</translation>
    </message>
    <message>
        <source>Its names can&apos;t be read (Permission denied)</source>
        <translation>Її вміст не прочитати (Permission denied)</translation>
    </message>
    <message>
        <source>; root can</source>
        <translation>; root може</translation>
    </message>
    <message>
        <source>Open</source>
        <translation>Відкрити</translation>
    </message>
    <message>
        <source>Rename...</source>
        <translation>Перейменувати...</translation>
    </message>
    <message>
        <source>Delete...</source>
        <translation>Видалити...</translation>
    </message>
    <message>
        <source>Copy path</source>
        <translation>Копіювати шлях</translation>
    </message>
    <message>
        <source>New folder...</source>
        <translation>Нова тека...</translation>
    </message>
    <message>
        <source>Watch file activity in %1</source>
        <translation>Стежити за активністю файлів у %1</translation>
    </message>
    <message>
        <source>Pull into</source>
        <translation>Скопіювати в</translation>
    </message>
    <message>
        <source>Pull</source>
        <translation>Копіювання з пристрою</translation>
    </message>
    <message>
        <source>%1 already has %2.
Replace?</source>
        <translation>У %1 вже є %2.
Замінити?</translation>
    </message>
    <message>
        <source>Folders can be pulled only where the shell can read them (not through run-as or root)</source>
        <translation>Теки можна скопіювати лише там, де їх читає shell (не через run-as чи root)</translation>
    </message>
    <message>
        <source>Folders left out (only files through run-as or root): %1</source>
        <translation>Теки пропущено (через run-as чи root лише файли): %1</translation>
    </message>
    <message>
        <source>Push into %1</source>
        <translation>Надіслати в %1</translation>
    </message>
    <message>
        <source>Push</source>
        <translation>Надсилання на пристрій</translation>
    </message>
    <message>
        <source>Pushing %1 of %2: %3</source>
        <translation>Надсилання %1 з %2: %3</translation>
    </message>
    <message>
        <source>Pulling %1 of %2: %3</source>
        <translation>Копіювання %1 з %2: %3</translation>
    </message>
    <message numerus="yes">
        <source>Pushed %n file(s)</source>
        <translation>
            <numerusform>Надіслано %n файл</numerusform>
            <numerusform>Надіслано %n файли</numerusform>
            <numerusform>Надіслано %n файлів</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Pulled %n item(s)</source>
        <translation>
            <numerusform>Скопійовано %n елемент</numerusform>
            <numerusform>Скопійовано %n елементи</numerusform>
            <numerusform>Скопійовано %n елементів</numerusform>
        </translation>
    </message>
    <message>
        <source>not copied: %1</source>
        <translation>не скопійовано: %1</translation>
    </message>
    <message>
        <source>Pulled into %1</source>
        <translation>Скопійовано в %1</translation>
    </message>
    <message>
        <source>Failed: %1</source>
        <translation>Не вдалося: %1</translation>
    </message>
    <message>
        <source>Rename</source>
        <translation>Перейменування</translation>
    </message>
    <message>
        <source>New name:</source>
        <translation>Нова назва:</translation>
    </message>
    <message>
        <source>Not a name: %1</source>
        <translation>Неприпустима назва: %1</translation>
    </message>
    <message>
        <source>%1 is already there</source>
        <translation>%1 уже є</translation>
    </message>
    <message>
        <source>Renamed %1 to %2</source>
        <translation>%1 перейменовано на %2</translation>
    </message>
    <message>
        <source>New folder</source>
        <translation>Нова тека</translation>
    </message>
    <message>
        <source>Name:</source>
        <translation>Назва:</translation>
    </message>
    <message>
        <source>Made %1</source>
        <translation>Створено %1</translation>
    </message>
    <message numerus="yes">
        <source>and %n more</source>
        <translation>
            <numerusform>і ще %n</numerusform>
            <numerusform>і ще %n</numerusform>
            <numerusform>і ще %n</numerusform>
        </translation>
    </message>
    <message>
        <source>Delete from %1 on the device, folders with all in them?

%2

This can&apos;t be undone.</source>
        <translation>Видалити з %1 на пристрої (теки з усім вмістом)?

%2

Це не можна скасувати.</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation>Видалення</translation>
    </message>
    <message numerus="yes">
        <source>Deleted %n item(s)</source>
        <translation>
            <numerusform>Видалено %n елемент</numerusform>
            <numerusform>Видалено %n елементи</numerusform>
            <numerusform>Видалено %n елементів</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>FileSystem</name>
    <message>
        <source>%1 free of %2 (%3%)</source>
        <translation>%1 вільно з %2 (%3%)</translation>
    </message>
    <message>
        <source>read</source>
        <translation>прочитано</translation>
    </message>
    <message>
        <source>modified</source>
        <translation>змінено</translation>
    </message>
    <message>
        <source>metadata changed</source>
        <translation>змінено метадані</translation>
    </message>
    <message>
        <source>closed after writing</source>
        <translation>закрито після запису</translation>
    </message>
    <message>
        <source>opened</source>
        <translation>відкрито</translation>
    </message>
    <message>
        <source>deleted</source>
        <translation>видалено</translation>
    </message>
    <message>
        <source>moved</source>
        <translation>переміщено</translation>
    </message>
    <message>
        <source>closed</source>
        <translation>закрито</translation>
    </message>
    <message>
        <source>unmounted</source>
        <translation>відмонтовано</translation>
    </message>
    <message>
        <source>too many events, some lost</source>
        <translation>забагато подій, частину втрачено</translation>
    </message>
    <message>
        <source>not watched any more</source>
        <translation>більше не відстежується</translation>
    </message>
    <message>
        <source>renamed or moved away (old name)</source>
        <translation>перейменовано або переміщено звідси (стара назва)</translation>
    </message>
    <message>
        <source>renamed or moved here (new name)</source>
        <translation>перейменовано або переміщено сюди (нова назва)</translation>
    </message>
    <message>
        <source>created</source>
        <translation>створено</translation>
    </message>
</context>
<context>
    <name>FileTransfer</name>
    <message>
        <source>adb stopped</source>
        <translation>adb зупинено</translation>
    </message>
    <message>
        <source>adb ended with code %1</source>
        <translation>adb завершився з кодом %1</translation>
    </message>
    <message>
        <source>adb did not start: %1</source>
        <translation>adb не запустився: %1</translation>
    </message>
    <message>
        <source>nothing came (the app or root can&apos;t read it?)</source>
        <translation>нічого не прийшло (застосунок чи root не може це прочитати?)</translation>
    </message>
    <message>
        <source>%1 of %2 bytes came</source>
        <translation>прийшло %1 з %2 байтів</translation>
    </message>
</context>
<context>
    <name>FilesView</name>
    <message>
        <source>File activity</source>
        <translation>Активність файлів</translation>
    </message>
    <message>
        <source>Partitions</source>
        <translation>Розділи</translation>
    </message>
    <message>
        <source>Disk I/O</source>
        <translation>Ввід-вивід диска</translation>
    </message>
    <message>
        <source>Folder</source>
        <translation>Тека</translation>
    </message>
    <message>
        <source>Process</source>
        <translation>Процес</translation>
    </message>
    <message>
        <source>Folder: what happens to its files (any app, no root needed for shared storage)
Process: the files it has open (another app&apos;s needs root)</source>
        <translation>Тека: що відбувається з її файлами (будь-який застосунок, для спільного сховища root не потрібен)
Процес: файли, які він відкрив (для іншого застосунку потрібен root)</translation>
    </message>
    <message>
        <source>Subfolders</source>
        <translation>Підтеки</translation>
    </message>
    <message>
        <source>Its subfolders too (at most 500; the ones made later are not watched)</source>
        <translation>Також її підтеки (не більше 500; створені пізніше не відстежуються)</translation>
    </message>
    <message>
        <source> s</source>
        <translation> с</translation>
    </message>
    <message>
        <source>How often the open files are read (a file open for less time may not be seen)</source>
        <translation>Як часто читати відкриті файли (файл, відкритий на коротший час, може бути не помічений)</translation>
    </message>
    <message>
        <source>As root</source>
        <translation>Від root</translation>
    </message>
    <message>
        <source>Start</source>
        <translation>Старт</translation>
    </message>
    <message>
        <source>Filter: a part of the path</source>
        <translation>Фільтр: частина шляху</translation>
    </message>
    <message>
        <source>Reads and closes</source>
        <translation>Читання і закриття</translation>
    </message>
    <message>
        <source>Also the events of files only read or closed without writing (there are a lot of them)</source>
        <translation>Також події файлів, які лише читали або закрили без запису (їх дуже багато)</translation>
    </message>
    <message>
        <source>Clear the events</source>
        <translation>Очистити події</translation>
    </message>
    <message>
        <source>Save the events shown as csv into this run&apos;s data folder</source>
        <translation>Зберегти показані події як csv у теку даних цього запуску</translation>
    </message>
    <message>
        <source>Stop</source>
        <translation>Стоп</translation>
    </message>
    <message>
        <source>Stopped: %1</source>
        <translation>Зупинено: %1</translation>
    </message>
    <message>
        <source>Folder on the device</source>
        <translation>Тека на пристрої</translation>
    </message>
    <message>
        <source>Process name (or &quot;Open files...&quot; in the process list)</source>
        <translation>Назва процесу (або «Відкриті файли...» у списку процесів)</translation>
    </message>
    <message>
        <source>Apps</source>
        <translation>Застосунки</translation>
    </message>
    <message>
        <source>&lt;b&gt;%1&lt;/b&gt; is a part of the system of %2.&lt;br&gt;&lt;br&gt;It is removed for the phone&apos;s user (pm uninstall --user 0) and its data goes; its copy in the system stays, so &quot;Restore system app...&quot; (or a factory reset) brings it back.&lt;br&gt;&lt;br&gt;Without some parts of the system the phone can misbehave or not start: remove only what you know.</source>
        <translation>&lt;b&gt;%1&lt;/b&gt; — частина системи %2.&lt;br&gt;&lt;br&gt;Його буде видалено для користувача телефона (pm uninstall --user 0), а його дані зникнуть; його копія в системі лишається, тож &quot;Відновити системний застосунок...&quot; (або скидання до заводських налаштувань) поверне його.&lt;br&gt;&lt;br&gt;Без деяких частин системи телефон може працювати неправильно або не запуститися: видаляйте лише те, що знаєте.</translation>
    </message>
    <message>
        <source>&lt;b&gt;%1&lt;/b&gt; is uninstalled from %2 (pm uninstall).&lt;br&gt;&lt;br&gt;Its data goes with it.</source>
        <translation>&lt;b&gt;%1&lt;/b&gt; буде видалено з %2 (pm uninstall).&lt;br&gt;&lt;br&gt;Його дані зникнуть разом із ним.</translation>
    </message>
    <message>
        <source>Yes, uninstall %1</source>
        <translation>Так, видалити %1</translation>
    </message>
    <message>
        <source>Uninstall</source>
        <translation>Видалити</translation>
    </message>
    <message>
        <source>Browse</source>
        <translation>Огляд</translation>
    </message>
    <message>
        <source>With su (rooted devices): apps&apos; own folders (/data/data/...) and other apps&apos; open files.
Without it a debuggable app&apos;s are read as the app (run-as)</source>
        <translation>Через su (пристрої з root): власні теки застосунків (/data/data/...) та відкриті файли інших застосунків.
Без нього файли debuggable застосунку читаються від його імені (run-as)</translation>
    </message>
    <message>
        <source>An app&apos;s own folder: /sdcard/Android/data/&lt;package&gt; (no root), /data/data/&lt;package&gt; (root, or run-as for a debuggable app)</source>
        <translation>Власна тека застосунку: /sdcard/Android/data/&lt;package&gt; (без root), /data/data/&lt;package&gt; (root або run-as для debuggable застосунку)</translation>
    </message>
    <message>
        <source>Every process with this name; a restarted app is found again.
Without root only the shell&apos;s own processes and debuggable apps (run-as) can be read</source>
        <translation>Усі процеси з цією назвою; перезапущений застосунок знаходиться знову.
Без root можна читати лише власні процеси shell та debuggable застосунки (run-as)</translation>
    </message>
    <message>
        <source>What to watch?</source>
        <translation>Що відстежувати?</translation>
    </message>
    <message>
        <source>No device</source>
        <translation>Немає пристрою</translation>
    </message>
    <message>
        <source>Not saved: %1</source>
        <translation>Не збережено: %1</translation>
    </message>
    <message numerus="yes">
        <source>Saved %n event(s) → %1</source>
        <translation>
            <numerusform>Збережено %n подію → %1</numerusform>
            <numerusform>Збережено %n події → %1</numerusform>
            <numerusform>Збережено %n подій → %1</numerusform>
        </translation>
    </message>
    <message>
        <source>Refresh</source>
        <translation>Оновити</translation>
    </message>
    <message>
        <source>All</source>
        <translation>Усі</translation>
    </message>
    <message>
        <source>Also the ones in memory (tmpfs, rootfs) and the ones shown twice under other names</source>
        <translation>Також розділи в пам&apos;яті (tmpfs, rootfs) і ті, що показані двічі під іншими назвами</translation>
    </message>
    <message>
        <source>Mounted on</source>
        <translation>Точка монтування</translation>
    </message>
    <message>
        <source>Device</source>
        <translation>Пристрій</translation>
    </message>
    <message>
        <source>Type</source>
        <translation>Тип</translation>
    </message>
    <message>
        <source>Mode</source>
        <translation>Режим</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>Розмір</translation>
    </message>
    <message>
        <source>Used</source>
        <translation>Зайнято</translation>
    </message>
    <message>
        <source>Free</source>
        <translation>Вільно</translation>
    </message>
    <message>
        <source>Use %</source>
        <translation>Зайнято %</translation>
    </message>
    <message>
        <source>Read and write rate of each disk, from /proc/diskstats</source>
        <translation>Швидкість читання і запису кожного диска, з /proc/diskstats</translation>
    </message>
    <message>
        <source>Log</source>
        <translation>Журнал</translation>
    </message>
    <message>
        <source>Write diskio.csv into this run&apos;s data folder</source>
        <translation>Писати diskio.csv у теку даних цього запуску</translation>
    </message>
    <message>
        <source>dumpsys diskstats: the sizes Android counted last (it counts them now and then, not at once)</source>
        <translation>dumpsys diskstats: розміри, які Android порахував востаннє (він рахує їх час від часу, а не одразу)</translation>
    </message>
    <message>
        <source>Install APK...</source>
        <translation>Встановити APK...</translation>
    </message>
    <message>
        <source>Install an APK from this computer (adb install; an installed app keeps its data).
An APK dropped on the list is installed too</source>
        <translation>Встановити APK з цього комп&apos;ютера (adb install; встановлений застосунок зберігає свої дані).
APK, перетягнутий на список, теж встановлюється</translation>
    </message>
    <message>
        <source>Restore system app...</source>
        <translation>Відновити системний застосунок...</translation>
    </message>
    <message>
        <source>A system app uninstalled for the phone&apos;s user back (cmd package install-existing)</source>
        <translation>Повернути системний застосунок, видалений для користувача телефона (cmd package install-existing)</translation>
    </message>
    <message>
        <source>Filter: a part of the package</source>
        <translation>Фільтр: частина назви пакета</translation>
    </message>
    <message>
        <source>Package</source>
        <translation>Пакет</translation>
    </message>
    <message>
        <source>App</source>
        <translation>Застосунок</translation>
    </message>
    <message>
        <source>Data</source>
        <translation>Дані</translation>
    </message>
    <message>
        <source>Cache</source>
        <translation>Кеш</translation>
    </message>
    <message>
        <source>Total</source>
        <translation>Усього</translation>
    </message>
    <message>
        <source>User</source>
        <translation>Користувача</translation>
    </message>
    <message>
        <source>System</source>
        <translation>Системний</translation>
    </message>
    <message>
        <source>No answer: %1</source>
        <translation>Немає відповіді: %1</translation>
    </message>
    <message>
        <source>Install an APK</source>
        <translation>Встановлення APK</translation>
    </message>
    <message>
        <source>Android apps (*.apk)</source>
        <translation>Застосунки Android (*.apk)</translation>
    </message>
    <message>
        <source>No device to install to</source>
        <translation>Немає пристрою, на який встановлювати</translation>
    </message>
    <message>
        <source>Another APK is being installed: wait for it</source>
        <translation>Уже встановлюється інший APK: дочекайтеся його</translation>
    </message>
    <message>
        <source>Installing %1 on %2... (the phone may ask to confirm)</source>
        <translation>Встановлення %1 на %2... (телефон може попросити підтвердження)</translation>
    </message>
    <message>
        <source>Installed %1</source>
        <translation>%1 встановлено</translation>
    </message>
    <message>
        <source>%1 not installed: %2</source>
        <translation>%1 не встановлено: %2</translation>
    </message>
    <message>
        <source>Install an older version</source>
        <translation>Встановлення старішої версії</translation>
    </message>
    <message>
        <source>A newer version of this app is installed.
Install %1 over it anyway (adb install -d)?</source>
        <translation>Встановлено новішу версію цього застосунку.
Усе одно встановити %1 поверх неї (adb install -d)?</translation>
    </message>
    <message>
        <source>Open files...</source>
        <translation>Відкриті файли...</translation>
    </message>
    <message>
        <source>The files its processes open and close (File activity; root, or a debuggable app)</source>
        <translation>Файли, які його процеси відкривають і закривають (Активність файлів; root або debuggable застосунок)</translation>
    </message>
    <message>
        <source>Browse its folder</source>
        <translation>Переглянути його теку</translation>
    </message>
    <message>
        <source>/data/data/&lt;package&gt; in Browse (root, or a debuggable app)</source>
        <translation>/data/data/&lt;package&gt; в Огляді (root або debuggable застосунок)</translation>
    </message>
    <message>
        <source>Force-stop</source>
        <translation>Примусово зупинити</translation>
    </message>
    <message>
        <source>am force-stop: the app and all its processes end</source>
        <translation>am force-stop: застосунок і всі його процеси завершуються</translation>
    </message>
    <message>
        <source>Uninstall...</source>
        <translation>Видалити...</translation>
    </message>
    <message>
        <source>pm uninstall: the app and its data go</source>
        <translation>pm uninstall: застосунок і його дані видаляються</translation>
    </message>
    <message>
        <source>no answer from the device</source>
        <translation>пристрій не відповів</translation>
    </message>
    <message>
        <source>%1 not force-stopped: %2</source>
        <translation>%1 не зупинено примусово: %2</translation>
    </message>
    <message>
        <source>No system app is uninstalled for the phone&apos;s user</source>
        <translation>Жоден системний застосунок не видалено для користувача телефона</translation>
    </message>
    <message>
        <source>Restore system app</source>
        <translation>Відновити системний застосунок</translation>
    </message>
    <message>
        <source>Uninstalled for the phone&apos;s user:</source>
        <translation>Видалені для користувача телефона:</translation>
    </message>
    <message>
        <source>Restoring %1...</source>
        <translation>Відновлення %1...</translation>
    </message>
    <message>
        <source>Restored %1</source>
        <translation>Відновлено %1</translation>
    </message>
    <message>
        <source>%1 not restored: %2</source>
        <translation>%1 не відновлено: %2</translation>
    </message>
    <message>
        <source>Copy package</source>
        <translation>Копіювати пакет</translation>
    </message>
    <message>
        <source>Uninstall %1</source>
        <translation>Видалення %1</translation>
    </message>
    <message>
        <source>Uninstalling %1...</source>
        <translation>Видалення %1...</translation>
    </message>
    <message>
        <source>Force-stopping %1...</source>
        <translation>Примусова зупинка %1...</translation>
    </message>
    <message>
        <source>A part of the system: removed for the phone&apos;s user, it can be restored</source>
        <translation>Частина системи: видаляється для користувача телефона, її можна відновити</translation>
    </message>
    <message>
        <source>Uninstalled %1 for the phone&apos;s user (Restore system app... brings it back)</source>
        <translation>%1 видалено для користувача телефона (&quot;Відновити системний застосунок...&quot; поверне його)</translation>
    </message>
    <message>
        <source>Uninstalled %1</source>
        <translation>%1 видалено</translation>
    </message>
    <message>
        <source>%1 not uninstalled: %2</source>
        <translation>%1 не видалено: %2</translation>
    </message>
    <message>
        <source>Force-stopped %1</source>
        <translation>%1 примусово зупинено</translation>
    </message>
</context>
<context>
    <name>LogcatView</name>
    <message>
        <source>Enable</source>
        <translation>Увімкнути</translation>
    </message>
    <message>
        <source>Start/Stop logcat</source>
        <translation>Запустити/припинити logcat</translation>
    </message>
    <message>
        <source>Which of the device&apos;s logs (logcat -b)</source>
        <translation>Які журнали пристрою (logcat -b)</translation>
    </message>
    <message>
        <source>Default logs</source>
        <translation>Типові журнали</translation>
    </message>
    <message>
        <source>All logs</source>
        <translation>Усі журнали</translation>
    </message>
    <message>
        <source>Lines from this level up</source>
        <translation>Рядки від цього рівня і вище</translation>
    </message>
    <message>
        <source>Verbose</source>
        <translation>Детальний</translation>
    </message>
    <message>
        <source>Debug</source>
        <translation>Налагодження</translation>
    </message>
    <message>
        <source>Info</source>
        <translation>Інформація</translation>
    </message>
    <message>
        <source>Warning</source>
        <translation>Попередження</translation>
    </message>
    <message>
        <source>Error</source>
        <translation>Помилка</translation>
    </message>
    <message>
        <source>Fatal</source>
        <translation>Критична</translation>
    </message>
    <message>
        <source>Tags</source>
        <translation>Теги</translation>
    </message>
    <message>
        <source>Only these tags (a part is enough), separated by commas</source>
        <translation>Лише ці теги (достатньо частини), через кому</translation>
    </message>
    <message>
        <source>App or PID</source>
        <translation>Застосунок або PID</translation>
    </message>
    <message>
        <source>Only this app (its package name) or these PIDs; Enter</source>
        <translation>Лише цей застосунок (назва пакета) або ці PID; Enter</translation>
    </message>
    <message>
        <source>Search</source>
        <translation>Пошук</translation>
    </message>
    <message>
        <source>Marked in the log; Enter: next, Shift+Enter: previous (Ctrl+F)</source>
        <translation>Позначається в журналі; Enter: наступне, Shift+Enter: попереднє (Ctrl+F)</translation>
    </message>
    <message>
        <source>Previous</source>
        <translation>Попереднє</translation>
    </message>
    <message>
        <source>Next</source>
        <translation>Наступне</translation>
    </message>
    <message>
        <source>Pause</source>
        <translation>Пауза</translation>
    </message>
    <message>
        <source>Pause the view (lines are kept and come when it goes on)</source>
        <translation>Призупинити перегляд (рядки зберігаються і з&apos;являться, коли він продовжиться)</translation>
    </message>
    <message>
        <source>Clear</source>
        <translation>Очистити</translation>
    </message>
    <message>
        <source>Clear the view</source>
        <translation>Очистити перегляд</translation>
    </message>
    <message>
        <source>Clear device log</source>
        <translation>Очистити журнал пристрою</translation>
    </message>
    <message>
        <source>Clear the device&apos;s log (logcat -c)</source>
        <translation>Очистити журнал пристрою (logcat -c)</translation>
    </message>
    <message>
        <source>Save</source>
        <translation>Зберегти</translation>
    </message>
    <message>
        <source>Save the lines shown to a file in the data folder</source>
        <translation>Зберегти показані рядки у файл у теці даних</translation>
    </message>
    <message>
        <source>Hide filter section</source>
        <translation>Сховати секцію фільтра</translation>
    </message>
    <message>
        <source>Focus</source>
        <translation>Фокус</translation>
    </message>
    <message>
        <source>Only the log: the controls hide (Esc or the button in the corner brings them back)</source>
        <translation>Лише журнал: елементи керування ховаються (Esc або кнопка в куті повертає їх)</translation>
    </message>
    <message>
        <source>Show the controls again (Esc)</source>
        <translation>Знову показати елементи керування (Esc)</translation>
    </message>
    <message>
        <source>Start match monitoring</source>
        <translation>Почати моніторинг наявності співпадінь</translation>
    </message>
    <message>
        <source>RegExp</source>
        <translation>RegExp</translation>
    </message>
    <message>
        <source>Use regexp</source>
        <translation>Використовувати регулярний вираз</translation>
    </message>
    <message>
        <source>Save filter</source>
        <translation>Зберегти фільтр</translation>
    </message>
    <message>
        <source>Delete current filter from saved</source>
        <translation>Видалити обраний фільтр зі збережених</translation>
    </message>
    <message>
        <source>The device&apos;s log is cleared</source>
        <translation>Журнал пристрою очищено</translation>
    </message>
    <message>
        <source>The device&apos;s log is not cleared: %1</source>
        <translation>Журнал пристрою не очищено: %1</translation>
    </message>
    <message>
        <source>no answer from the device</source>
        <translation>пристрій не відповів</translation>
    </message>
    <message>
        <source>%1 crashed (PID %2)</source>
        <translation>%1 впав (PID %2)</translation>
    </message>
    <message>
        <source>%1 is not responding</source>
        <translation>%1 не відповідає</translation>
    </message>
    <message>
        <source>%1 is not running; its lines are shown once it starts</source>
        <translation>%1 не запущено; його рядки з&apos;являться, щойно він запуститься</translation>
    </message>
    <message>
        <source>%1: PID %2; followed when it starts again</source>
        <translation>%1: PID %2; відстежується й після перезапуску</translation>
    </message>
    <message>
        <source>Not saved: %1</source>
        <translation>Не збережено: %1</translation>
    </message>
    <message>
        <source>Saved the log → %1</source>
        <translation>Журнал збережено → %1</translation>
    </message>
    <message>
        <source>Show filter section</source>
        <translation>Показати секцію фільтра</translation>
    </message>
</context>
<context>
    <name>MainWindow</name>
    <message>
        <source>MainWindow</source>
        <translation></translation>
    </message>
    <message>
        <source>Show about info</source>
        <translation>Показати інформацію про</translation>
    </message>
    <message>
        <source>&amp;Tools</source>
        <translation>&amp;Інструменти</translation>
    </message>
    <message>
        <source>Get Android &amp;platform-tools (adb)...</source>
        <translation>Отримати Android &amp;platform-tools (adb)...</translation>
    </message>
    <message>
        <source>Connect over &amp;Wi-Fi...</source>
        <translation>Під&apos;єднати через &amp;Wi-Fi...</translation>
    </message>
    <message>
        <source>Take a &amp;screenshot of the device</source>
        <translation>Зробити &amp;знімок екрана пристрою</translation>
    </message>
    <message>
        <source>&amp;Record the device&apos;s screen / stop</source>
        <translation>&amp;Записати екран пристрою / зупинити</translation>
    </message>
    <message>
        <source>&amp;Help</source>
        <translation>&amp;Довідка</translation>
    </message>
    <message>
        <source>User &amp;manual</source>
        <translation>&amp;Посібник користувача</translation>
    </message>
    <message>
        <source>&amp;About</source>
        <translation>&amp;Про програму</translation>
    </message>
    <message>
        <source>Check for &amp;updates...</source>
        <translation>Перевірити &amp;оновлення...</translation>
    </message>
    <message>
        <source>&amp;Contributing</source>
        <translation>&amp;Участь у розробці</translation>
    </message>
    <message>
        <source>Report a &amp;problem</source>
        <translation>Повідомити про &amp;проблему</translation>
    </message>
    <message>
        <source>Support &amp;Ukraine</source>
        <translation>Підтримати &amp;Україну</translation>
    </message>
    <message>
        <source>About &amp;Qt</source>
        <translation>Про &amp;Qt</translation>
    </message>
    <message>
        <source>Version %1 is available</source>
        <translation>Доступна версія %1</translation>
    </message>
    <message>
        <source>Update to version %1...</source>
        <translation>Оновити до версії %1...</translation>
    </message>
    <message>
        <source>Check for updates</source>
        <translation>Перевірка оновлень</translation>
    </message>
    <message>
        <source>This is the latest version, %1.</source>
        <translation>Це найновіша версія, %1.</translation>
    </message>
    <message>
        <source>Could not find out about newer versions: %1</source>
        <translation>Не вдалося дізнатися про новіші версії: %1</translation>
    </message>
    <message>
        <source>What is new, and how to get it</source>
        <translation>Що нового і як це отримати</translation>
    </message>
    <message>
        <source>No adb found: get Android platform-tools</source>
        <translation>adb не знайдено: отримати Android platform-tools</translation>
    </message>
    <message>
        <source>About</source>
        <translation>Про...</translation>
    </message>
    <message>
        <source>Application targeted to make testers life easy :)&lt;br&gt;Monitor memory and CPU using top and dumpsys through ADB.&lt;br&gt;Log statistics to csv files, show charts etc...&lt;br&gt;&lt;br&gt;</source>
        <translation>Прикладка призначена для полегшення життя тестерів :) &lt;br&gt;Для моніторингу пам&apos;яті та процесора за допомогою top та dumpsys використовуючи ADB&lt;br&gt;Логування статистики в csv файл, відображення графіків та ін... &lt;br&gt;&lt;br&gt;</translation>
    </message>
    <message>
        <source>Creator: </source>
        <translation>Створено: </translation>
    </message>
    <message>
        <source>Compiled with QT: </source>
        <translation>Зібрано в QT: </translation>
    </message>
    <message>
        <source>Runtime QT: </source>
        <translation>Середовище QT: </translation>
    </message>
    <message>
        <source>Compiler GCC: </source>
        <translation>Компілятор GCC: </translation>
    </message>
    <message>
        <source>MinGW32: </source>
        <translation>MinGW32: </translation>
    </message>
    <message>
        <source>MinGW64: </source>
        <translation>MinGW64: </translation>
    </message>
    <message>
        <source>Compiler clang: </source>
        <translation>Компілятор clang: </translation>
    </message>
    <message>
        <source>Compiler msvc: </source>
        <translation>Компілятор msvc: </translation>
    </message>
    <message>
        <source>Project sources: </source>
        <translation>Сирці проекта: </translation>
    </message>
    <message>
        <source>&lt;a href=&quot;%1&quot;&gt;Support Ukraine&lt;/a&gt; in its fight for independence against the empire.</source>
        <translation>&lt;a href=&quot;%1&quot;&gt;Підтримайте Україну&lt;/a&gt; у боротьбі за незалежність проти імперії.</translation>
    </message>
    <message>
        <source>This copy was not built for a release (it is a development build or a distribution&apos;s package), so it cannot tell how new it is. The releases are &lt;a href=&quot;%1&quot;&gt;here&lt;/a&gt;.</source>
        <translation>Цю копію зібрано не для випуску (це збірка для розробки або пакет дистрибутива), тож вона не може сказати, наскільки вона нова. Випуски - &lt;a href=&quot;%1&quot;&gt;тут&lt;/a&gt;.</translation>
    </message>
    <message>
        <source>Version %1</source>
        <translation>Версія %1</translation>
    </message>
    <message>
        <source>Version %1 of %2 is out, made on %3. This one is %4, of %5.</source>
        <translation>Вийшла версія %1 програми %2, зібрана %3. Ця - %4, від %5.</translation>
    </message>
    <message>
        <source>No notes came with it.</source>
        <translation>Опису змін немає.</translation>
    </message>
    <message>
        <source>Update now</source>
        <translation>Оновити зараз</translation>
    </message>
    <message>
        <source>Open the release page</source>
        <translation>Відкрити сторінку випуску</translation>
    </message>
    <message>
        <source>Skip this version</source>
        <translation>Пропустити цю версію</translation>
    </message>
    <message>
        <source>Later</source>
        <translation>Пізніше</translation>
    </message>
    <message>
        <source>Update</source>
        <translation>Оновлення</translation>
    </message>
    <message>
        <source>Version %1 is in place. Restart now to use it?</source>
        <translation>Версію %1 встановлено. Перезапустити зараз, щоб нею користуватися?</translation>
    </message>
    <message>
        <source>Version %1 starts the next time the program does.</source>
        <translation>Версія %1 запуститься наступного разу, коли запуститься програма.</translation>
    </message>
    <message>
        <source>Could not start %1. Start it by hand, or take the new version from the release page.</source>
        <translation>Не вдалося запустити %1. Запустіть його вручну або завантажте нову версію зі сторінки випуску.</translation>
    </message>
    <message>
        <source>Settings</source>
        <translation>Налаштування</translation>
    </message>
</context>
<context>
    <name>PlatformTools</name>
    <message>
        <source>Google&apos;s list of packages is not readable: %1</source>
        <translation>Список пакетів Google не читається: %1</translation>
    </message>
    <message>
        <source>Google has no Platform-Tools %1 for this system</source>
        <translation>У Google немає Platform-Tools %1 для цієї системи</translation>
    </message>
    <message>
        <source>Google&apos;s list of packages has no terms for Platform-Tools</source>
        <translation>У списку пакетів Google немає умов для Platform-Tools</translation>
    </message>
    <message>
        <source>Google&apos;s list of packages has no Platform-Tools</source>
        <translation>У списку пакетів Google немає Platform-Tools</translation>
    </message>
</context>
<context>
    <name>PlatformToolsDialog</name>
    <message>
        <source>Android platform-tools</source>
        <translation>Android platform-tools</translation>
    </message>
    <message>
        <source>androidprocmon talks to the phone through adb, which is part of Google&apos;s &lt;a href=&quot;%1&quot;&gt;Android SDK Platform-Tools&lt;/a&gt;. Google&apos;s terms do not allow passing adb on together with another program, so it is not included; it can be downloaded from Google here instead.</source>
        <translation>androidprocmon спілкується з телефоном через adb, що входить до &lt;a href=&quot;%1&quot;&gt;Android SDK Platform-Tools&lt;/a&gt; від Google. Умови Google не дозволяють поширювати adb разом з іншою програмою, тому його не включено; натомість його можна завантажити з Google тут.</translation>
    </message>
    <message>
        <source>No adb is found now.</source>
        <translation>Зараз adb не знайдено.</translation>
    </message>
    <message>
        <source>adb used now: %1</source>
        <translation>Зараз використовується adb: %1</translation>
    </message>
    <message>
        <source>Your distribution has adb too, and updates it with the rest of the system:</source>
        <translation>Ваш дистрибутив теж має adb і оновлює його разом з рештою системи:</translation>
    </message>
    <message>
        <source>Asking Google which version is the latest...</source>
        <translation>Питаємо в Google, яка версія найновіша...</translation>
    </message>
    <message>
        <source>I have read Google&apos;s terms above and agree to them</source>
        <translation>Я прочитав(ла) умови Google вище і погоджуюся з ними</translation>
    </message>
    <message>
        <source>Download</source>
        <translation>Завантажити</translation>
    </message>
    <message>
        <source>Could not find out from Google which version is the latest: %1&lt;br&gt;Platform-Tools can also be downloaded from &lt;a href=&quot;%2&quot;&gt;Google&apos;s page&lt;/a&gt;, and set in Settings.</source>
        <translation>Не вдалося дізнатися в Google, яка версія найновіша: %1&lt;br&gt;Platform-Tools також можна завантажити зі &lt;a href=&quot;%2&quot;&gt;сторінки Google&lt;/a&gt; і вказати в Налаштуваннях.</translation>
    </message>
    <message>
        <source>Platform-Tools %1 (%2 MB) goes into %3.</source>
        <translation>Platform-Tools %1 (%2 МБ) буде розміщено в %3.</translation>
    </message>
    <message>
        <source>It is there already: downloading it again only replaces it.</source>
        <translation>Вона вже там: повторне завантаження лише замінить її.</translation>
    </message>
    <message>
        <source>Version %1, downloaded before, is replaced.</source>
        <translation>Версію %1, завантажену раніше, буде замінено.</translation>
    </message>
    <message>
        <source>Its adb is stopped for that, and with it what runs on the phone now (top, logcat).</source>
        <translation>Для цього її adb буде зупинено, а з ним і те, що зараз працює на телефоні (top, logcat).</translation>
    </message>
    <message>
        <source>Google&apos;s terms for it:</source>
        <translation>Умови Google для неї:</translation>
    </message>
    <message>
        <source>Could not make the folder %1</source>
        <translation>Не вдалося створити теку %1</translation>
    </message>
    <message>
        <source>Downloading Platform-Tools %1...</source>
        <translation>Завантаження Platform-Tools %1...</translation>
    </message>
    <message>
        <source>The download failed: %1</source>
        <translation>Завантаження не вдалося: %1</translation>
    </message>
    <message>
        <source>The downloaded file is not the one Google states (its checksum differs), so it was thrown away. Try again later.</source>
        <translation>Завантажений файл не той, що вказує Google (його контрольна сума відрізняється), тому його видалено. Спробуйте пізніше.</translation>
    </message>
    <message>
        <source>Platform-Tools %1 is ready, and is the adb used from now on:&lt;br&gt;%2&lt;br&gt;&lt;br&gt;Settings &gt; adb Path changes it back.</source>
        <translation>Platform-Tools %1 готові, і відтепер використовується цей adb:&lt;br&gt;%2&lt;br&gt;&lt;br&gt;Налаштування &gt; Шлях до adb змінює його назад.</translation>
    </message>
    <message>
        <source>The downloaded zip has no adb in it</source>
        <translation>У завантаженому zip немає adb</translation>
    </message>
    <message>
        <source>Could not unpack Platform-Tools: %1</source>
        <translation>Не вдалося розпакувати Platform-Tools: %1</translation>
    </message>
    <message>
        <source>Could not remove the old %1: is a program still using it?</source>
        <translation>Не вдалося видалити стару %1: можливо, якась програма ще її використовує?</translation>
    </message>
    <message>
        <source>Could not put Platform-Tools in %1</source>
        <translation>Не вдалося розмістити Platform-Tools у %1</translation>
    </message>
</context>
<context>
    <name>ProcessListView</name>
    <message>
        <source>Click to sort by the column, again for the other way round.
Shift+click (or Ctrl+click) to sort by one more column.</source>
        <translation>Клацніть, щоб сортувати за стовпцем, ще раз — у зворотному порядку.
Shift+клац (або Ctrl+клац) — сортувати ще й за цим стовпцем.</translation>
    </message>
    <message>
        <source>Refresh</source>
        <translation>Оновити</translation>
    </message>
    <message>
        <source>Filter: a name, user, PID...</source>
        <translation>Фільтр: назва, користувач, PID...</translation>
    </message>
    <message>
        <source>Shows the processes where any column contains this text</source>
        <translation>Показує процеси, у яких будь-який стовпець містить цей текст</translation>
    </message>
    <message>
        <source>Auto</source>
        <translation>Авто</translation>
    </message>
    <message>
        <source>Update the list again and again, keeping the sort, filter and selection</source>
        <translation>Оновлювати список знову і знову, зберігаючи сортування, фільтр і виділення</translation>
    </message>
    <message>
        <source> s</source>
        <translation> с</translation>
    </message>
    <message>
        <source>Pause between updates</source>
        <translation>Пауза між оновленнями</translation>
    </message>
    <message>
        <source>Auto-update stopped: %1</source>
        <translation>Автооновлення зупинено: %1</translation>
    </message>
    <message>
        <source>Monitor Process</source>
        <translation>Моніторити процес</translation>
    </message>
    <message>
        <source>Threads...</source>
        <translation>Потоки...</translation>
    </message>
    <message>
        <source>The threads of the process and the CPU each uses</source>
        <translation>Потоки процесу і скільки процесора використовує кожен</translation>
    </message>
    <message>
        <source>Open files...</source>
        <translation>Відкриті файли...</translation>
    </message>
    <message>
        <source>The files it opens and closes, how much it reads and writes (Files tab; another app&apos;s needs root)</source>
        <translation>Файли, які він відкриває і закриває, скільки читає і пише (вкладка «Файли»; для іншого застосунку потрібен root)</translation>
    </message>
    <message>
        <source>End (terminate)</source>
        <translation>Завершити (terminate)</translation>
    </message>
    <message>
        <source>SIGTERM: asks the process to end</source>
        <translation>SIGTERM: просить процес завершитися</translation>
    </message>
    <message>
        <source>Kill</source>
        <translation>Вбити</translation>
    </message>
    <message>
        <source>SIGKILL: ends it at once</source>
        <translation>SIGKILL: завершує одразу</translation>
    </message>
    <message>
        <source>Pause</source>
        <translation>Призупинити</translation>
    </message>
    <message>
        <source>SIGSTOP: the process stops running until resumed</source>
        <translation>SIGSTOP: процес не виконується, доки його не продовжать</translation>
    </message>
    <message>
        <source>Resume</source>
        <translation>Продовжити</translation>
    </message>
    <message>
        <source>SIGCONT: a paused process runs again</source>
        <translation>SIGCONT: призупинений процес знову виконується</translation>
    </message>
    <message>
        <source>Priority</source>
        <translation>Пріоритет</translation>
    </message>
    <message>
        <source>Highest</source>
        <translation>Найвищий</translation>
    </message>
    <message>
        <source>High</source>
        <translation>Високий</translation>
    </message>
    <message>
        <source>Above normal</source>
        <translation>Вище звичайного</translation>
    </message>
    <message>
        <source>Normal</source>
        <translation>Звичайний</translation>
    </message>
    <message>
        <source>Below normal</source>
        <translation>Нижче звичайного</translation>
    </message>
    <message>
        <source>Low</source>
        <translation>Низький</translation>
    </message>
    <message>
        <source>Lowest</source>
        <translation>Найнижчий</translation>
    </message>
    <message>
        <source>Without root only the shell&apos;s own processes (the ones it started) can be changed</source>
        <translation>Без root можна змінювати лише власні процеси оболонки (ті, що вона запустила)</translation>
    </message>
    <message>
        <source>Force-stop app</source>
        <translation>Примусово зупинити застосунок</translation>
    </message>
    <message>
        <source>am force-stop %1: the app and all its processes end (no root needed)</source>
        <translation>am force-stop %1: застосунок і всі його процеси завершуються (root не потрібен)</translation>
    </message>
    <message>
        <source>Copy PID</source>
        <translation>Копіювати PID</translation>
    </message>
    <message>
        <source>Copy name</source>
        <translation>Копіювати назву</translation>
    </message>
    <message>
        <source>As root (su)</source>
        <translation>Від root (su)</translation>
    </message>
    <message>
        <source>Run the actions above with su (rooted devices): needed for other users&apos; processes</source>
        <translation>Виконувати дії вище через su (пристрої з root): потрібно для процесів інших користувачів</translation>
    </message>
    <message>
        <source>End %1</source>
        <translation>Завершити %1</translation>
    </message>
    <message>
        <source>%1 is a part of Android: the device restarts (or misbehaves) when it ends.
End it anyway?</source>
        <translation>%1 є частиною Android: коли він завершиться, пристрій перезапуститься (або працюватиме неправильно).
Все одно завершити?</translation>
    </message>
    <message>
        <source>Killed %1 (%2)</source>
        <translation>%1 (%2) вбито</translation>
    </message>
    <message>
        <source>Asked %1 (%2) to end</source>
        <translation>%1 (%2) попрошено завершитися</translation>
    </message>
    <message>
        <source>Paused %1 (%2)</source>
        <translation>%1 (%2) призупинено</translation>
    </message>
    <message>
        <source>Resumed %1 (%2)</source>
        <translation>%1 (%2) продовжено</translation>
    </message>
    <message>
        <source>Priority of %1 (%2) set to nice %3</source>
        <translation>Пріоритет %1 (%2) встановлено: nice %3</translation>
    </message>
    <message>
        <source>Force-stopped %1</source>
        <translation>%1 примусово зупинено</translation>
    </message>
    <message>
        <source>Not done: su is not on this device (untick &quot;As root&quot; in the menu)</source>
        <translation>Не виконано: на цьому пристрої немає su (зніміть «Від root» у меню)</translation>
    </message>
    <message>
        <source>Not permitted: the process belongs to another user. Root is needed (&quot;As root&quot; in the menu); an app can be ended with Force-stop.</source>
        <translation>Не дозволено: процес належить іншому користувачеві. Потрібен root («Від root» у меню); застосунок можна завершити примусовою зупинкою.</translation>
    </message>
    <message>
        <source>Not done: the process has ended already</source>
        <translation>Не виконано: процес уже завершився</translation>
    </message>
    <message>
        <source>Not done: %1</source>
        <translation>Не виконано: %1</translation>
    </message>
    <message>
        <source>no answer from the device</source>
        <translation>пристрій не відповів</translation>
    </message>
    <message>
        <source>Processes: %1</source>
        <translation>Процесів: %1</translation>
    </message>
    <message>
        <source>Shown: %1 of %2</source>
        <translation>Показано: %1 з %2</translation>
    </message>
</context>
<context>
    <name>QObject</name>
    <message>
        <source>Charts Top</source>
        <translation>Графіки Top</translation>
    </message>
    <message>
        <source>Charts Dumpsys</source>
        <translation>Графіки Dumpsys</translation>
    </message>
</context>
<context>
    <name>ReleaseCheck</name>
    <message>
        <source>The answer about the latest release could not be read.</source>
        <translation>Не вдалося прочитати відповідь про останній випуск.</translation>
    </message>
</context>
<context>
    <name>RemoteFiles</name>
    <message>
        <source>No answer from the device</source>
        <translation>Пристрій не відповів</translation>
    </message>
    <message>
        <source>It ended with code %1</source>
        <translation>Завершилося з кодом %1</translation>
    </message>
</context>
<context>
    <name>ScreenCapture</name>
    <message>
        <source>No picture came from the device</source>
        <translation>Від пристрою не прийшло зображення</translation>
    </message>
    <message>
        <source>adb did not start: %1</source>
        <translation>adb не запустився: %1</translation>
    </message>
</context>
<context>
    <name>ScreenCaptureView</name>
    <message>
        <source>Screenshot</source>
        <translation>Знімок екрана</translation>
    </message>
    <message>
        <source>A screenshot of the device: saved into the data folder and copied to the clipboard</source>
        <translation>Знімок екрана пристрою: зберігається в папку даних і копіюється в буфер обміну</translation>
    </message>
    <message>
        <source>Saved %1 (copied to the clipboard)</source>
        <translation>Збережено %1 (скопійовано в буфер обміну)</translation>
    </message>
    <message>
        <source>Saved %1</source>
        <translation>Збережено %1</translation>
    </message>
    <message>
        <source>Nothing saved: %1</source>
        <translation>Нічого не збережено: %1</translation>
    </message>
    <message>
        <source>Saving...</source>
        <translation>Збереження...</translation>
    </message>
    <message>
        <source>Stop %1:%2</source>
        <translation>Стоп %1:%2</translation>
    </message>
    <message>
        <source>Stop the recording and save it (it stops by itself after %1 minutes)</source>
        <translation>Зупинити запис і зберегти його (він зупиниться сам через %1 хв)</translation>
    </message>
    <message>
        <source>Record</source>
        <translation>Запис</translation>
    </message>
    <message>
        <source>Record the device&apos;s screen into the data folder (up to %1 minutes)</source>
        <translation>Записати екран пристрою в папку даних (до %1 хв)</translation>
    </message>
</context>
<context>
    <name>SettingsWindow</name>
    <message>
        <source>Dialog</source>
        <translation>Діалог</translation>
    </message>
    <message>
        <source>Stats Dir:</source>
        <translation>Тека статистики:</translation>
    </message>
    <message>
        <source>Logcat lines kept:</source>
        <translation>Рядків logcat зберігати:</translation>
    </message>
    <message>
        <source>The logcat view keeps this many lines (older ones go): more uses more memory</source>
        <translation>Перегляд logcat зберігає стільки рядків (старіші зникають): більше — більше пам&apos;яті</translation>
    </message>
    <message>
        <source>Look for a newer version once a day</source>
        <translation>Шукати новішу версію раз на день</translation>
    </message>
    <message>
        <source>Once a day, quietly: a newer version shows in the status bar. Help &gt; Check for updates asks at once.</source>
        <translation>Раз на день, непомітно: нова версія з’являється в рядку стану. Довідка &gt; Перевірити оновлення питає одразу.</translation>
    </message>
    <message>
        <source>adb Path</source>
        <translation>Шлях до adb</translation>
    </message>
    <message>
        <source>Download...</source>
        <translation>Завантажити...</translation>
    </message>
    <message>
        <source>Download Google&apos;s Android platform-tools (adb)</source>
        <translation>Завантажити Android platform-tools (adb) від Google</translation>
    </message>
    <message>
        <source>...</source>
        <translation></translation>
    </message>
    <message>
        <source>Data folder:</source>
        <translation>Тека даних:</translation>
    </message>
    <message>
        <source>Where csv logs and saved charts go (a folder for each run). Empty: %1</source>
        <translation>Куди зберігаються журнали csv і графіки (тека для кожного запуску). Порожньо: %1</translation>
    </message>
    <message>
        <source>Data folder</source>
        <translation>Тека даних</translation>
    </message>
    <message>
        <source>Settings saved</source>
        <translation>Налаштування збережено</translation>
    </message>
    <message>
        <source>Select adb</source>
        <translation>Обрати adb</translation>
    </message>
    <message>
        <source>Files (adb*);;All Files (*)</source>
        <translation>Файли (adb*);;Всі файли (*)</translation>
    </message>
</context>
<context>
    <name>SystemInfo</name>
    <message>
        <source>Device</source>
        <translation>Пристрій</translation>
    </message>
    <message>
        <source>Model</source>
        <translation>Модель</translation>
    </message>
    <message>
        <source>Brand</source>
        <translation>Бренд</translation>
    </message>
    <message>
        <source>Serial</source>
        <translation>Серійний номер</translation>
    </message>
    <message>
        <source>Android</source>
        <translation>Android</translation>
    </message>
    <message>
        <source>Security patch</source>
        <translation>Патч безпеки</translation>
    </message>
    <message>
        <source>Build</source>
        <translation>Збірка</translation>
    </message>
    <message>
        <source>Build type</source>
        <translation>Тип збірки</translation>
    </message>
    <message>
        <source>Fingerprint</source>
        <translation>Відбиток збірки</translation>
    </message>
    <message>
        <source>Baseband</source>
        <translation>Модем</translation>
    </message>
    <message>
        <source>Bootloader</source>
        <translation>Завантажувач</translation>
    </message>
    <message>
        <source>ABIs</source>
        <translation>ABI</translation>
    </message>
    <message>
        <source>Kernel</source>
        <translation>Ядро ОС</translation>
    </message>
    <message>
        <source>Uptime</source>
        <translation>Час роботи</translation>
    </message>
    <message>
        <source>Treble</source>
        <translation>Treble</translation>
    </message>
    <message>
        <source>Encryption</source>
        <translation>Шифрування</translation>
    </message>
    <message>
        <source>Verified boot</source>
        <translation>Перевірене завантаження</translation>
    </message>
    <message>
        <source>Time zone</source>
        <translation>Часовий пояс</translation>
    </message>
    <message>
        <source>CPU</source>
        <translation>Процесор</translation>
    </message>
    <message>
        <source>Chip</source>
        <translation>Чип</translation>
    </message>
    <message>
        <source>Platform</source>
        <translation>Платформа</translation>
    </message>
    <message>
        <source>Cores</source>
        <translation>Ядра</translation>
    </message>
    <message>
        <source>offline</source>
        <translation>вимкнене</translation>
    </message>
    <message>
        <source>core</source>
        <translation>ядро</translation>
    </message>
    <message>
        <source>Clusters</source>
        <translation>Кластери</translation>
    </message>
    <message>
        <source>Governor</source>
        <translation>Регулятор</translation>
    </message>
    <message>
        <source>Features</source>
        <translation>Можливості</translation>
    </message>
    <message>
        <source>GPU</source>
        <translation>Графіка</translation>
    </message>
    <message>
        <source>OpenGL ES</source>
        <translation>OpenGL ES</translation>
    </message>
    <message>
        <source>Memory</source>
        <translation>Пам&apos;ять</translation>
    </message>
    <message>
        <source>Total</source>
        <translation>Усього</translation>
    </message>
    <message>
        <source>Used</source>
        <translation>Зайнято</translation>
    </message>
    <message>
        <source>Available</source>
        <translation>Доступно</translation>
    </message>
    <message>
        <source>Free</source>
        <translation>Вільно</translation>
    </message>
    <message>
        <source>Cached</source>
        <translation>Кеш</translation>
    </message>
    <message>
        <source>Buffers</source>
        <translation>Буфери</translation>
    </message>
    <message>
        <source>Swap</source>
        <translation>Swap</translation>
    </message>
    <message>
        <source>Battery</source>
        <translation>Батарея</translation>
    </message>
    <message>
        <source>Level</source>
        <translation>Рівень</translation>
    </message>
    <message>
        <source>Status</source>
        <translation>Стан</translation>
    </message>
    <message>
        <source>Health</source>
        <translation>Справність</translation>
    </message>
    <message>
        <source>Plugged</source>
        <translation>Живлення</translation>
    </message>
    <message>
        <source>Temperature</source>
        <translation>Температура</translation>
    </message>
    <message>
        <source>Voltage</source>
        <translation>Напруга</translation>
    </message>
    <message>
        <source>Technology</source>
        <translation>Технологія</translation>
    </message>
    <message>
        <source>Charge</source>
        <translation>Заряд</translation>
    </message>
    <message>
        <source>Display</source>
        <translation>Екран</translation>
    </message>
    <message>
        <source>physical %1</source>
        <translation>фізична %1</translation>
    </message>
    <message>
        <source>Resolution</source>
        <translation>Роздільність</translation>
    </message>
    <message>
        <source>Density</source>
        <translation>Щільність</translation>
    </message>
    <message>
        <source>Refresh rate</source>
        <translation>Частота оновлення</translation>
    </message>
    <message>
        <source>Network</source>
        <translation>Мережа</translation>
    </message>
    <message>
        <source>Storage</source>
        <translation>Сховище</translation>
    </message>
    <message>
        <source>%1 used of %2 (%3%), %4 free</source>
        <translation>%1 зайнято з %2 (%3%), %4 вільно</translation>
    </message>
</context>
<context>
    <name>SystemInfoView</name>
    <message>
        <source>Refresh</source>
        <translation>Оновити</translation>
    </message>
    <message>
        <source>Read the device&apos;s information again</source>
        <translation>Прочитати відомості про пристрій ще раз</translation>
    </message>
    <message>
        <source>Copy all as text</source>
        <translation>Копіювати все як текст</translation>
    </message>
    <message>
        <source>Save text</source>
        <translation>Зберегти текст</translation>
    </message>
    <message>
        <source>Save as text into this run&apos;s data folder</source>
        <translation>Зберегти як текст у теку даних цього запуску</translation>
    </message>
    <message>
        <source>Save JSON</source>
        <translation>Зберегти JSON</translation>
    </message>
    <message>
        <source>Save as JSON into this run&apos;s data folder</source>
        <translation>Зберегти як JSON у теку даних цього запуску</translation>
    </message>
    <message>
        <source>Name</source>
        <translation>Назва</translation>
    </message>
    <message>
        <source>Value</source>
        <translation>Значення</translation>
    </message>
    <message>
        <source>Copied</source>
        <translation>Скопійовано</translation>
    </message>
    <message>
        <source>Copy value</source>
        <translation>Копіювати значення</translation>
    </message>
    <message>
        <source>Copy line</source>
        <translation>Копіювати рядок</translation>
    </message>
    <message>
        <source>No device to read</source>
        <translation>Немає пристрою для читання</translation>
    </message>
    <message>
        <source>Reading %1...</source>
        <translation>Читання %1...</translation>
    </message>
    <message>
        <source>No answer from %1: %2</source>
        <translation>Немає відповіді від %1: %2</translation>
    </message>
    <message>
        <source>%1, read at %2</source>
        <translation>%1, прочитано о %2</translation>
    </message>
    <message>
        <source>Not saved: %1</source>
        <translation>Не збережено: %1</translation>
    </message>
    <message>
        <source>Saved the device&apos;s information → %1</source>
        <translation>Відомості про пристрій збережено → %1</translation>
    </message>
</context>
<context>
    <name>ThreadMonitor</name>
    <message>
        <source>TID</source>
        <translation>TID</translation>
    </message>
    <message>
        <source>Name</source>
        <translation>Назва</translation>
    </message>
    <message>
        <source>State</source>
        <translation>Стан</translation>
    </message>
    <message>
        <source>CPU %</source>
        <translation>Процесор %</translation>
    </message>
    <message>
        <source>CPU time s</source>
        <translation>Час процесора, с</translation>
    </message>
    <message>
        <source>Priority</source>
        <translation>Пріоритет</translation>
    </message>
    <message>
        <source>Nice</source>
        <translation>Nice</translation>
    </message>
    <message>
        <source>Core</source>
        <translation>Ядро</translation>
    </message>
</context>
<context>
    <name>ThreadsDialog</name>
    <message>
        <source>Threads of %1 (%2)</source>
        <translation>Потоки %1 (%2)</translation>
    </message>
    <message>
        <source> s</source>
        <translation> с</translation>
    </message>
    <message>
        <source>How often</source>
        <translation>Як часто</translation>
    </message>
    <message>
        <source>Reading the threads...</source>
        <translation>Читання потоків...</translation>
    </message>
    <message>
        <source>100% is one core busy (as top&apos;s %CPU)</source>
        <translation>100% — одне ядро повністю зайняте (як %CPU у top)</translation>
    </message>
    <message numerus="yes">
        <source>%n thread(s)</source>
        <translation>
            <numerusform>%n потік</numerusform>
            <numerusform>%n потоки</numerusform>
            <numerusform>%n потоків</numerusform>
        </translation>
    </message>
    <message>
        <source>%1; the process: %2% (%3 cores) in the last %4 s</source>
        <translation>%1; процес: %2% (%3 ядра) за останні %4 с</translation>
    </message>
    <message>
        <source>Stopped: %1</source>
        <translation>Зупинено: %1</translation>
    </message>
</context>
<context>
    <name>TopMonitorView</name>
    <message>
        <source>Clear</source>
        <translation>Очистити</translation>
    </message>
    <message>
        <source>Start</source>
        <translation>Старт</translation>
    </message>
    <message>
        <source>Enter part of app name; several: a, b</source>
        <translation>Кінець назви застосунку; кілька: a, b</translation>
    </message>
    <message>
        <source>The end of the process name; several processes separated by commas</source>
        <translation>Кінець назви процесу; кілька процесів через кому</translation>
    </message>
    <message>
        <source>The process the charts show (the table and the csv files have all of them)</source>
        <translation>Процес, який показують графіки (у таблиці та csv-файлах є всі)</translation>
    </message>
    <message>
        <source>Log</source>
        <translation>Лог</translation>
    </message>
    <message>
        <source>Enable/disable writing to file</source>
        <translation>Включити/виключити запис до файлу</translation>
    </message>
    <message>
        <source>100% = device</source>
        <translation>100% = пристрій</translation>
    </message>
    <message>
        <source>Charts: CPU as a part of the whole device.
Toybox top counts every core as 100% (&quot;800%cpu&quot; on 8 cores);
ticked, its CPU values are divided by the number of cores.
The table and the csv keep top&apos;s own values.</source>
        <translation>Графіки: процесор як частка всього пристрою.
Toybox top рахує кожне ядро як 100% («800%cpu» на 8 ядрах);
коли позначено, його значення процесора діляться на кількість ядер.
Таблиця і csv зберігають власні значення top.</translation>
    </message>
    <message>
        <source>Open the folder of the csv files</source>
        <translation>Відкрити теку з файлами csv</translation>
    </message>
    <message>
        <source>Timeout</source>
        <translation>Інтервал</translation>
    </message>
    <message>
        <source>Stop</source>
        <translation>Зупинити</translation>
    </message>
</context>
<context>
    <name>Updater</name>
    <message>
        <source>Update</source>
        <translation>Оновлення</translation>
    </message>
    <message>
        <source>%1 cannot be changed here. Download the new version from the release page instead.</source>
        <translation>Тут не можна змінити %1. Завантажте нову версію зі сторінки випуску.</translation>
    </message>
    <message>
        <source>Could not write %1: %2</source>
        <translation>Не вдалося записати %1: %2</translation>
    </message>
    <message>
        <source>Downloading %1...</source>
        <translation>Завантаження %1...</translation>
    </message>
    <message>
        <source>Neither the size nor a checksum of %1 is known: it can&apos;t be checked</source>
        <translation>Невідомі ні розмір, ні контрольна сума %1: його не можна перевірити</translation>
    </message>
    <message>
        <source>Stop</source>
        <translation>Зупинити</translation>
    </message>
    <message>
        <source>nothing came for a minute</source>
        <translation>хвилину нічого не надходило</translation>
    </message>
    <message>
        <source>The download failed: %1</source>
        <translation>Завантаження не вдалося: %1</translation>
    </message>
    <message>
        <source>The downloaded file is not the one released (its checksum differs), so it was thrown away. Try again later, or take it from the release page.</source>
        <translation>Завантажений файл не той, що випущено (контрольна сума інша), тому його відкинуто. Спробуйте пізніше або візьміть його зі сторінки випуску.</translation>
    </message>
    <message>
        <source>Could not put the new version in place of %1.</source>
        <translation>Не вдалося поставити нову версію на місце %1.</translation>
    </message>
</context>
<context>
    <name>WifiDialog</name>
    <message>
        <source>Connect over Wi-Fi</source>
        <translation>Під&apos;єднати через Wi-Fi</translation>
    </message>
    <message>
        <source>Android 11 and newer: Wireless debugging</source>
        <translation>Android 11 і новіші: бездротове налагодження</translation>
    </message>
    <message>
        <source>On the phone: Developer options &gt; Wireless debugging (on) &gt; &quot;Pair device with pairing code&quot;. The phone and this computer must be on the same Wi-Fi. Pairing is needed once.</source>
        <translation>На телефоні: Параметри розробника &gt; Бездротове налагодження (увімкнути) &gt; &quot;Підключити пристрій за допомогою коду&quot;. Телефон і цей комп&apos;ютер мають бути в одній мережі Wi-Fi. Створювати пару потрібно один раз.</translation>
    </message>
    <message>
        <source>192.168.1.20:37099</source>
        <translation>192.168.1.20:37099</translation>
    </message>
    <message>
        <source>6 digits</source>
        <translation>6 цифр</translation>
    </message>
    <message>
        <source>Pair</source>
        <translation>Створити пару</translation>
    </message>
    <message>
        <source>IP address and port:</source>
        <translation>IP-адреса і порт:</translation>
    </message>
    <message>
        <source>Pairing code:</source>
        <translation>Код:</translation>
    </message>
    <message>
        <source>Then connect to the IP address and port shown on the Wireless debugging screen (another port than for pairing; found by itself after pairing when it can be):</source>
        <translation>Потім під&apos;єднайтеся до IP-адреси і порту, показаних на екрані бездротового налагодження (інший порт, ніж для пари; знаходиться сам після створення пари, коли це можливо):</translation>
    </message>
    <message>
        <source>192.168.1.20:41027</source>
        <translation>192.168.1.20:41027</translation>
    </message>
    <message>
        <source>Connect</source>
        <translation>Під&apos;єднати</translation>
    </message>
    <message>
        <source>Any Android: switch over from USB</source>
        <translation>Будь-який Android: перейти з USB</translation>
    </message>
    <message>
        <source>With the phone connected over USB (chosen in the device list) and on Wi-Fi: it is told to listen on port %1, then connected over Wi-Fi, and the cable can go. It listens until it restarts.</source>
        <translation>Телефон під&apos;єднано через USB (вибрано у списку пристроїв) і до Wi-Fi: йому кажуть слухати порт %1, потім під&apos;єднуються через Wi-Fi, і кабель можна від&apos;єднати. Він слухає до перезапуску.</translation>
    </message>
    <message>
        <source>Switch to Wi-Fi</source>
        <translation>Перейти на Wi-Fi</translation>
    </message>
    <message>
        <source>Connected over the network</source>
        <translation>Під&apos;єднані через мережу</translation>
    </message>
    <message>
        <source>Disconnect</source>
        <translation>Від&apos;єднати</translation>
    </message>
    <message>
        <source>USB: %1 %2</source>
        <translation>USB: %1 %2</translation>
    </message>
    <message>
        <source>No phone over USB is chosen in the device list.</source>
        <translation>У списку пристроїв не вибрано телефон, під&apos;єднаний через USB.</translation>
    </message>
    <message>
        <source>(no answer: it took too long)</source>
        <translation>(немає відповіді: це тривало надто довго)</translation>
    </message>
    <message>
        <source>Pairing needs the IP address and port (like 192.168.1.20:37099) and the 6-digit code the phone shows.</source>
        <translation>Для пари потрібні IP-адреса і порт (наприклад 192.168.1.20:37099) та 6-значний код, який показує телефон.</translation>
    </message>
    <message>
        <source>Pairing failed. Check the code (it changes each time the pairing dialog opens) and that both are on the same Wi-Fi.</source>
        <translation>Пару не створено. Перевірте код (він змінюється щоразу, коли відкривається вікно пари) і що обидва пристрої в одній мережі Wi-Fi.</translation>
    </message>
    <message>
        <source>Paired. Looking for the address to connect to...</source>
        <translation>Пару створено. Шукаємо адресу для під&apos;єднання...</translation>
    </message>
    <message>
        <source>Type the port shown under &quot;IP address &amp; Port&quot; on the Wireless debugging screen, then Connect.</source>
        <translation>Введіть порт, показаний під &quot;IP-адреса і порт&quot; на екрані бездротового налагодження, і натисніть Під&apos;єднати.</translation>
    </message>
    <message>
        <source>Connect needs the IP address and port, like 192.168.1.20:41027.</source>
        <translation>Для під&apos;єднання потрібні IP-адреса і порт, наприклад 192.168.1.20:41027.</translation>
    </message>
    <message>
        <source>Connected: %1 shows up in the device list.</source>
        <translation>Під&apos;єднано: %1 з&apos;явиться у списку пристроїв.</translation>
    </message>
    <message>
        <source>Not connected. The phone may have another address or port now, or ask to allow this computer.</source>
        <translation>Не під&apos;єднано. Можливо, у телефона тепер інша адреса чи порт, або він просить дозволити цей комп&apos;ютер.</translation>
    </message>
    <message>
        <source>The phone has no Wi-Fi address: is it connected to Wi-Fi?</source>
        <translation>У телефона немає адреси Wi-Fi: він під&apos;єднаний до Wi-Fi?</translation>
    </message>
    <message>
        <source>The phone is %1 on Wi-Fi.</source>
        <translation>Адреса телефона у Wi-Fi: %1.</translation>
    </message>
    <message>
        <source>The phone did not switch to Wi-Fi.</source>
        <translation>Телефон не перейшов на Wi-Fi.</translation>
    </message>
    <message>
        <source>Disconnected.</source>
        <translation>Від&apos;єднано.</translation>
    </message>
    <message>
        <source>Not disconnected.</source>
        <translation>Не від&apos;єднано.</translation>
    </message>
</context>
<context>
    <name>ZipArchive</name>
    <message>
        <source>Could not read %1: %2</source>
        <translation>Не вдалося прочитати %1: %2</translation>
    </message>
    <message>
        <source>%1 is not a whole zip file</source>
        <translation>%1 не є цілим zip-файлом</translation>
    </message>
    <message>
        <source>%1 is a Zip64 file, which cannot be unpacked here</source>
        <translation>%1 є файлом Zip64, який тут не розпакувати</translation>
    </message>
    <message>
        <source>Could not make the folder %1</source>
        <translation>Не вдалося створити теку %1</translation>
    </message>
    <message>
        <source>%1 has an entry outside its folder: %2</source>
        <translation>%1 має запис поза своєю текою: %2</translation>
    </message>
    <message>
        <source>%1 is encrypted</source>
        <translation>%1 зашифровано</translation>
    </message>
    <message>
        <source>%1: %2 does not unpack</source>
        <translation>%1: %2 не розпаковується</translation>
    </message>
    <message>
        <source>%1: %2 is packed in a way that cannot be unpacked here</source>
        <translation>%1: %2 запаковано так, що тут не розпакувати</translation>
    </message>
    <message>
        <source>%1: %2 is damaged (its checksum differs)</source>
        <translation>%1: %2 пошкоджено (контрольна сума відрізняється)</translation>
    </message>
    <message>
        <source>%1: could not make the link %2 to %3</source>
        <translation>%1: не вдалося створити посилання %2 на %3</translation>
    </message>
    <message>
        <source>Could not write %1: %2</source>
        <translation>Не вдалося записати %1: %2</translation>
    </message>
</context>
<context>
    <name>adbExecute</name>
    <message>
        <source>SU</source>
        <translation>SU</translation>
    </message>
    <message>
        <source>Execute as root (su; the device has to be rooted)</source>
        <translation>Виконувати як root (su; пристрій має бути з root)</translation>
    </message>
    <message>
        <source>Run the last command again and again</source>
        <translation>Виконувати останню команду знову і знову</translation>
    </message>
    <message>
        <source> s</source>
        <translation> с</translation>
    </message>
    <message>
        <source>Pause between the runs</source>
        <translation>Пауза між запусками</translation>
    </message>
    <message>
        <source>Snippets</source>
        <translation>Шаблони</translation>
    </message>
    <message>
        <source>Quick commands (yours: console_snippets in the config folder, &quot;name|command&quot;)</source>
        <translation>Швидкі команди (свої: console_snippets у теці налаштувань, &quot;назва|команда&quot;)</translation>
    </message>
    <message>
        <source>Another console (a shell of its own)</source>
        <translation>Ще одна консоль (зі своєю оболонкою)</translation>
    </message>
    <message>
        <source>Find in output</source>
        <translation>Знайти у виводі</translation>
    </message>
    <message>
        <source>Enter: next, Shift+Enter: previous (Ctrl+F)</source>
        <translation>Enter: наступне, Shift+Enter: попереднє (Ctrl+F)</translation>
    </message>
    <message>
        <source>Save the output to a file in the data folder</source>
        <translation>Зберегти вивід у файл у теці даних</translation>
    </message>
    <message>
        <source>Clear the output (Ctrl+L)</source>
        <translation>Очистити вивід (Ctrl+L)</translation>
    </message>
    <message>
        <source>Shell %1</source>
        <translation>Оболонка %1</translation>
    </message>
    <message>
        <source>Packages</source>
        <translation>Пакети</translation>
    </message>
    <message>
        <source>Third-party packages</source>
        <translation>Сторонні пакети</translation>
    </message>
    <message>
        <source>Path of a package</source>
        <translation>Шлях пакета</translation>
    </message>
    <message>
        <source>Force-stop an app</source>
        <translation>Примусово зупинити застосунок</translation>
    </message>
    <message>
        <source>Start an app</source>
        <translation>Запустити застосунок</translation>
    </message>
    <message>
        <source>Clear an app&apos;s data</source>
        <translation>Очистити дані застосунку</translation>
    </message>
    <message>
        <source>Key: Home</source>
        <translation>Клавіша: Додому</translation>
    </message>
    <message>
        <source>Key: Back</source>
        <translation>Клавіша: Назад</translation>
    </message>
    <message>
        <source>Type text</source>
        <translation>Ввести текст</translation>
    </message>
    <message>
        <source>Screenshot to /sdcard</source>
        <translation>Знімок екрана в /sdcard</translation>
    </message>
    <message>
        <source>Screen size and density</source>
        <translation>Розмір і щільність екрана</translation>
    </message>
    <message>
        <source>Battery</source>
        <translation>Батарея</translation>
    </message>
    <message>
        <source>Properties</source>
        <translation>Властивості</translation>
    </message>
    <message>
        <source>Free storage</source>
        <translation>Вільне місце</translation>
    </message>
    <message>
        <source>Memory</source>
        <translation>Пам&apos;ять</translation>
    </message>
    <message>
        <source>Running activities</source>
        <translation>Запущені активності</translation>
    </message>
    <message>
        <source>Not saved: %1</source>
        <translation>Не збережено: %1</translation>
    </message>
    <message>
        <source>Saved the output → %1</source>
        <translation>Вивід збережено → %1</translation>
    </message>
    <message>
        <source>Use Loop</source>
        <translation>Зациклити команду</translation>
    </message>
</context>
<context>
    <name>adbViewer</name>
    <message>
        <source>Refresh</source>
        <translation>Оновити</translation>
    </message>
    <message>
        <source> Android: - </source>
        <translation> Android: - </translation>
    </message>
    <message>
        <source> SDK: - </source>
        <translation> SDK: - </translation>
    </message>
    <message>
        <source>Read the list of devices again (the monitors stop if their device is gone)</source>
        <translation>Прочитати список пристроїв знову (монітори зупиняються, якщо їхній пристрій зник)</translation>
    </message>
    <message>
        <source>Wi-Fi...</source>
        <translation>Wi-Fi...</translation>
    </message>
    <message>
        <source>Connect a phone over Wi-Fi</source>
        <translation>Під&apos;єднати телефон через Wi-Fi</translation>
    </message>
    <message>
        <source>Logcat</source>
        <translation>Logcat</translation>
    </message>
    <message>
        <source>Execute</source>
        <translation>Виконати</translation>
    </message>
    <message>
        <source>Process List</source>
        <translation>Список процесів</translation>
    </message>
    <message>
        <source>Top Process Stat Log</source>
        <translation>Моніторинг процесу top</translation>
    </message>
    <message>
        <source>Dumpsys Proc meminfo</source>
        <translation>Моніторинг процесу dumpsys</translation>
    </message>
    <message>
        <source>No device found: connect one with USB debugging on (Settings &gt; Developer options), or over Wi-Fi.</source>
        <translation>Пристроїв не знайдено: під&apos;єднайте пристрій з увімкненим налагодженням USB (Налаштування &gt; Параметри розробника) або через Wi-Fi.</translation>
    </message>
    <message>
        <source>The monitors stopped with %1 and start again when it is back.</source>
        <translation>Монітори зупинилися разом з %1 і запустяться знову, коли він повернеться.</translation>
    </message>
</context>
<context>
    <name>chartManager</name>
    <message>
        <source>&quot;%1&quot; is in a window of its own</source>
        <translation>«%1» відкрито в окремому вікні</translation>
    </message>
    <message>
        <source>Put it back</source>
        <translation>Повернути на місце</translation>
    </message>
    <message>
        <source>Return the chart to its place (or double-click the title of its window)</source>
        <translation>Повернути графік на його місце (або двічі клацніть заголовок його вікна)</translation>
    </message>
</context>
<context>
    <name>mainContainer</name>
    <message>
        <source>CPU</source>
        <translation>Процесор</translation>
    </message>
    <message>
        <source>Device</source>
        <translation>Пристрій</translation>
    </message>
    <message>
        <source>Files</source>
        <translation>Файли</translation>
    </message>
    <message>
        <source>Reset All Charts</source>
        <translation>Скинути всі графіки</translation>
    </message>
    <message>
        <source>Move/zoom charts
On: dragging a chart moves it, the mouse wheel zooms it
Off: the charts stay put and the wheel scrolls the charts&apos; page</source>
        <translation>Рух/масштаб графіків
Увімкнено: перетягування рухає графік, коліщатко миші масштабує його
Вимкнено: графіки стоять на місці, а коліщатко прокручує сторінку графіків</translation>
    </message>
    <message>
        <source>Hide Top</source>
        <translation>Сховати секцію top</translation>
    </message>
    <message>
        <source>Hide Dumpsys</source>
        <translation>Сховати секцію dumpsys</translation>
    </message>
    <message>
        <source>Range(min): </source>
        <translation>Діапазон(хв): </translation>
    </message>
    <message>
        <source>Flow</source>
        <translation>Потік</translation>
    </message>
    <message>
        <source>After this time data on chart will move out so it will look like a flow</source>
        <translation>Після цього часу старі данні на графіках будуть видалятись та рухатись як потік</translation>
    </message>
    <message>
        <source>Fit all charts and follow new data again
(a double-click fits one chart)</source>
        <translation>Вмістити всі графіки і знову стежити за новими даними
(подвійне клацання вміщує один графік)</translation>
    </message>
    <message>
        <source>Save all charts as png images to the log folder</source>
        <translation>Зберегти всі графіки як png зображення до теки логування</translation>
    </message>
    <message>
        <source>Choose output format</source>
        <translation>Вибрати формат виводу</translation>
    </message>
    <message>
        <source>Set image width</source>
        <translation>Встановити ширину зображення</translation>
    </message>
    <message>
        <source>Set image height</source>
        <translation>Встановити зображення висоти</translation>
    </message>
    <message>
        <source>Open the folder of this run&apos;s csv files and saved charts</source>
        <translation>Відкрити теку цього запуску з файлами csv і збереженими графіками</translation>
    </message>
    <message>
        <source>Show Top</source>
        <translation>Показати секцію top</translation>
    </message>
    <message>
        <source>Show Dumpsys</source>
        <translation>Показати секцію dumpsys</translation>
    </message>
    <message>
        <source>Not saved: could not make %1</source>
        <translation>Не збережено: не вдалося створити %1</translation>
    </message>
    <message>
        <source>Saved %1 charts → %2</source>
        <translation>Збережено графіків: %1 → %2</translation>
    </message>
    <message>
        <source>No chart was saved into %1</source>
        <translation>Жоден графік не збережено в %1</translation>
    </message>
</context>
<context>
    <name>mainContainerForm</name>
    <message>
        <source>mainContainerForm</source>
        <translation>mainContainerForm</translation>
    </message>
    <message>
        <source>ADB manager</source>
        <translation>ADB менеджер</translation>
    </message>
    <message>
        <source>Charts Manager</source>
        <translation>Менеджер графіків</translation>
    </message>
</context>
<context>
    <name>notify</name>
    <message>
        <source>Nothing is saved there yet: %1</source>
        <translation>Там ще нічого не збережено: %1</translation>
    </message>
</context>
</TS>
