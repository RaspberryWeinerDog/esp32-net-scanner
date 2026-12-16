# esp32-net-scanner

Портативное пентест-устройство на базе ESP32 с OLED-экраном 128×64 и четырьмя кнопками. Подключение к своей Wi-Fi сети, набор пароля, измерения и редактирование настроек доступны с кнопок. Для автономной работы плата должна получать питание.

Проект рассчитан на базовый ESP32CH340C с 4МБ flash-памяти и Wi-Fi 2.4 ГГц. Драйвер экрана — SSD1306 I2C. 

## 0. Предисловие

Может случиться такая ситуация, что в твоей конфигурации проекта прошивка будет работать с ошибками, или не встанет, или случится что-нибудь еще...
В таком случае я предлагаю ручками исправить код конкретно под твою ситуацию


## 1. Подключение

Подключение выполняется следующим образом:

| OLED | ESP32 | Назначение |
|---|---|---|
| GND | GND | Общая земля |
| VCC | 3V3 | Питание 3,3 В |
| SCL | D22 | Тактирование I2C |
| SDA | D21 | Данные I2C |
| K4 | D26 | Назад * |
| K3 | D25 | Выбор # |
| K2 | D33 | Вниз v |
| K1 | D32 | Вверх ^ |

## 2. Загрузка через VS Code

1. Распакуй ZIP в новую папку. В VS Code открой папку esp32-net-scanner, где находится platformio.ini.
2. Установи расширение PlatformIO IDE, дождись загрузки зависимостей.
3. Подключи ESP32 data кабелем. Нажми:  Build → Upload. Перед загрузкой зажми BOOT на ESP32 и не отпускай до конца процесса.
4. Дождись вывода SUCCESS в терминал. Отпусти BOOT и нажми EN. Появятся короткая заставка с результатом проверки OLED и главное меню.

## 3. Как пользоваться

- Верхняя и вторая кнопки листают пункты и символы.
- Короткое нажатие # выполняет выбранное действие. Длинное нажатие # показывает полный текст строки. В редакторе длинное нажатие # подтверждает ввод.
- Короткое нажатие * возвращает назад. В редакторе стирает один символ, на пустой строке отменяет ввод. Длинное нажатие * возвращает на главный экран.
- После сна первое нажатие будит экран. Таймер относится к экрану, измерения продолжаются.
- В окне подтверждения выбран No. Для удаления, перезапуска или сброса выбери Yes и нажми #.

Открой WiFi Analyzer → Scan networks, дождись списка, выбери свою сеть и нажми #. В Network details выдели Connect и нажми #. Для защищённой сети стрелками выбери символ, нажми # и повтори для остальных символов. Введённые символы заменяются на звёздочки. Доступны латиница, цифры, пробел и печатные символы ASCII. Для завершения ввода удерживай #.

После получения IP выбери Save network. Новый сохранённый профиль становится единственным профилем автоподключения. Менять его можно через Saved networks → name → Auto. До четырёх профилей, один профиль на SSID. Открытая сеть требует подтверждения. Поддерживаются открытые сети и персональные WPA/WPA2, а также совместимые с этим ядром WPA3. Пароль от 8 до 63 байт. Скрытые имена можно показать как hidden, подключение требует видимого имени, К СКРЫТОЙ СЕТИ ПОДКЛЮЧИТЬСЯ НЕЛЬЗЯ!!! Привязка сохранённой сети идёт по SSID.

## 4. Встроенные сервисы

| Раздел | Функционал |
|---|---|
| WiFi Analyzer | Scan networks показывает до 28 сильнейших точек по RSSI. Число в заголовке учитывает все найденные записи. У сети доступны сведения о канале и защите, подключение и наблюдение за сигналом. Scan settings управляет показом скрытых точек. |
| Signal Monitor | Current network измеряет текущее подключение раз в 1, 2 или 5 с. Select network находит выбранную точку по её идентификатору повторным поиском примерно раз в 5 с. Такой поиск может временно увеличивать задержку Wi-Fi. Graph рисует 20, 40 или 60 последних выборок, статистика учитывает всю текущую сессию. При новом запуске начинается новая история. |
| Channel Analyzer | Analyze channels показывает количество точек и максимальный RSSI для каналов региона. Выбери строку для оценки перекрытия. Channel graph рисует столбцы по возрастанию номера канала. Best channel сравнивает доступные 1, 6 и 11 для ширины 20 МГц. Ниже балл — слабее оценённое соседство. |
| Network Info | Connection показывает SSID, состояние и RSSI. IP information показывает адрес ESP32, шлюз и маску, DNS information → Test DNS запрашивает example.com через системный резолвер. Возможен ответ из кеша. WiFi interface показывает MAC самой платы и возможности точки. В Statistics есть время связи, разрывы, повторные подключения и RSSI. |
| Ping Monitor | Подключись к Wi-Fi. Выбери шлюз, один из внешних адресов или один IPv4, например 192.168.1.1. Включай Continuous перед выбором цели. Graph показывает последние 60 результатов, точки у нижней границы обозначают тайм-ауты. Выход из графика возвращает к измерению, выход из самого измерения останавливает его. ICMP может блокироваться, поэтому потеря ответов сама по себе не доказывает отсутствие интернета. |
| Port Monitor | Добавь своё устройство через Add device → имя → IPv4. Затем Add service → название → известный TCP-порт. Выбери сохранённый сервис → Check TCP или Live monitor. Каждая проверка открывает и закрывает одно соединение с выбранным сервисом. В истории хранятся 12 последних результатов. До четырёх устройств и четырёх сервисов на каждом. Интервал повтора 15, 30 или 60 с. Успешное соединение подтверждает приём TCP, работоспособность конкретного приложения проверяется отдельно. |

Дисплей показывает до четырёх строк между заголовком и строкой подсказок. График занимает две строки. Стрелки работают и на информационных экранах. Для просмотра длинных строк удерживай #.

## 5. Настройки

- WiFi settings — включение радио, подключение, отключение, профили и повторные попытки. Попытка соединения ограничена 18 с. После разрыва при включённом Reconnect очередная попытка начинается через 20 с. Явное Disconnect прекращает повторные попытки до нового подключения или перезапуска.
- Display — контраст, сон, поворот на 180°, инверсия и проверочная картинка. У OLED нет отдельной подсветки.
- Buttons — подавление дребезга, время удержания, автоповтор и проверка кнопок. Для выхода из проверки удерживай *.
- System info — модель, ядра, частота, flash, свободная куча, время работы и состояние NVS. Для обновления зайди повторно или отправь R.
- Interface — диагностика адресов 0x3C и 0x3D, журнал кнопок.
- Storage — количество записей, удаление истории, профилей сети или устройств. История измерений хранится в ОЗУ. Сохранённые пароли и параметры лежат в NVS без дополнительного шифрования. При ошибке NVS экран показывает предупреждение, изменения могут действовать только до выключения.
- Restart перезагружает плату. Factory reset очищает пространство настроек приложения и перезагружает плату. Для обоих действий нужно подтверждение.

## 6. USB и диагностика

Диагностику в прошивку я добавил т.к. в процессе тестировнаия у меня откинулся экран, а новый ждать по некоторым обстоятельствам порядка 2 недель... Ну и оставил.

Открой PlatformIO Monitor на 115200, при необходимости нажми EN. После каждой команды нажимай Enter. Номер выбирает действие, U и D перемещают курсор, # выбирает строку, 0 или * возвращает, H открывает главное меню, R повторно выводит экран. Для Wi-Fi набери 1, Enter, затем 1, Enter. При вводе текста передай целую строку или /cancel для отмены. Если значение начинается с двух косых черт либо совпадает с /cancel, добавь одну косую черту в начало.

Управлять устройством через USB можно даже при неисправном или отсутствующем дисплее.

### Команды управления через USB

| Команда | Действие |
|---|---|
| U | Перемещение вверх |
| D | Перемещение вниз |
| # | Выбор пункта |
| 0 или * | Назад |
| H | Главное меню |
| R | Повторный вывод экрана |
| Номер пункта | Переход к выбранному пункту |
| /cancel | Отмена ввода текста |

### Диагностика дисплея

Перейди в Settings → Interface → I2C diagnostics.

| Сообщение | Значение |
|---|---|
| ACK 0x3C | Устройство обнаружено по адресу 0x3C |
| ACK 0x3D | Устройство обнаружено по адресу 0x3D |
| No ACK 0x3C/0x3D | Устройство не отвечает по обоим адресам |
| I2C init failed | Ошибка инициализации шины I2C |

Для повторной диагностики выбери Probe again.

### Диагностика кнопок

Перейди в Settings → Buttons → Button test.

- DOWN — кнопка нажата.
- free — кнопка отпущена.

Если состояние кнопки не изменяется при нажатии, проверь подключение соответствующего GPIO, качество контактов и исправность кнопки.

Для выхода удерживай *.

### Диагностика Wi-Fi

Если устройство не обнаруживает сеть или не может подключиться к ней, проверь:

- Включён ли Wi-Fi в Settings → WiFi settings.
- Работает ли точка доступа в диапазоне 2,4 ГГц.
- Правильность введённого пароля.
- Уровень сигнала RSSI.
- Получила ли ESP32 IP-адрес.

==🔴ВНИМАНИЕ!!!                                ==
==🔴ESP32-WROOM-32 не поддерживает Wi-Fi 5 ГГц.==

### Диагностика системных ошибок

Перейди в Settings → System info для просмотра информации о состоянии устройства.

При возникновении ошибок NVS настройки могут не сохраняться после перезагрузки. В таком случае можно воспользоваться Factory reset.

==🔴ВНИМАНИЕ!!!  Factory reset удаляет сохранённые настройки==
==🔴приложения, профили Wi-Fi и добавленные устройства.     ==

### Возможные проблемы при загрузке прошивки

| Ошибка | Возможное решение |
|---|---|
| Wrong boot mode detected | Зажми BOOT при появлении Connecting... |
| Failed to connect to ESP32 | Проверь USB-кабель, COM-порт и режим загрузки |
| Access is denied | Закрой Serial Monitor и другие программы, использующие COM-порт |
| COM-порт не обнаружен | Проверь драйвер CH340C и USB-кабель |
| Нечитаемые символы в терминале | Установи скорость передачи данных 115200 бод |
| Чёрный экран после прошивки | Отпусти BOOT, нажми EN и проверь диагностику I2C |

Статус: Завершён / On Hold. Проект завершён. Дальнейшая разработка временно приостановлена, но может быть возобновлена в будущем.

---

# esp32-net-scanner

A portable ESP32-based pentesting device with a 128×64 OLED display and four buttons. You can connect to your own Wi-Fi network, enter passwords, take measurements, and edit settings using the buttons. The board requires a power supply for standalone operation.

The project is designed for a standard ESP32 with CH340C, 4 MB of flash memory, and 2.4 GHz Wi-Fi. The display driver is SSD1306 (I2C).

## 0. Preface

Depending on your hardware configuration, the firmware might have some bugs, fail to upload, or something else might go wrong...
In that case, I'd suggest manually adjusting the code to suit your particular setup.

## 1. Wiring

Connect everything as follows:

| OLED | ESP32 | Purpose |
|---|---|---|
| GND | GND | Common ground |
| VCC | 3V3 | 3.3 V power supply |
| SCL | D22 | I2C clock |
| SDA | D21 | I2C data |
| K4 | D26 | Back (*) |
| K3 | D25 | Select (#) |
| K2 | D33 | Down (v) |
| K1 | D32 | Up (^) |

## 2. Uploading via VS Code

1. Extract the ZIP archive into a new folder. In VS Code, open the esp32-net-scanner folder containing platformio.ini.
2. Install the PlatformIO IDE extension and wait for the dependencies to download.
3. Connect the ESP32 using a USB data cable. Click Build → Upload. Before uploading, hold down the BOOT button on the ESP32 and keep it pressed until the process is complete.
4. Wait for SUCCESS to appear in the terminal. Release BOOT and press EN. A short splash screen with the OLED test result will appear, followed by the main menu.

## 3. How to use

- The top and second buttons scroll through menu items and characters.
- A short press of # performs the selected action. A long press of # displays the full text of the selected line. In the text editor, a long press of # confirms the input.
- A short press of * takes you back. In the text editor, it deletes one character or cancels input if the line is empty. A long press of * returns to the main screen.
- When the display is asleep, the first button press wakes it up. The sleep timer only affects the display; measurements continue running.
- No is selected by default in confirmation dialogs. To delete, restart, or reset something, select Yes and press #.

Open WiFi Analyzer → Scan networks, wait for the list, select your network, and press #. In Network details, highlight Connect and press #. For a secured network, use the arrow buttons to select a character, press #, and repeat for the remaining characters. Entered characters are replaced with asterisks. Latin letters, numbers, spaces, and printable ASCII characters are supported. Hold # to finish entering the password.

After obtaining an IP address, select Save network. The newly saved profile becomes the only profile used for automatic connection. You can change it through Saved networks → name → Auto. Up to four profiles are supported, with one profile per SSID. Connecting to an open network requires confirmation. Open networks, WPA/WPA2 Personal, and WPA3 versions compatible with the current core are supported. Passwords must be between 8 and 63 bytes long. Hidden SSIDs can be displayed as hidden, but connecting requires a visible network name. YOU CANNOT CONNECT TO A HIDDEN NETWORK!!! Saved networks are identified by their SSID.

## 4. Built-in services

| Section | Functionality |
|---|---|
| WiFi Analyzer | Scan networks displays up to 28 access points with the strongest RSSI. The number in the header includes all detected entries. You can view channel and security information, connect to a network, and monitor its signal. Scan settings controls whether hidden access points are displayed. |
| Signal Monitor | Current network measures the current connection every 1, 2, or 5 seconds. Select network finds the selected access point by its identifier by rescanning approximately every 5 seconds. This may temporarily increase Wi-Fi latency. Graph displays the last 20, 40, or 60 samples, while statistics cover the entire current session. Starting a new session clears the previous history. |
| Channel Analyzer | Analyze channels displays the number of access points and the maximum RSSI for channels available in the selected region. Select a row to view the estimated channel overlap. Channel graph displays bars in ascending channel order. Best channel compares available channels 1, 6, and 11 for a channel width of 20 MHz. A lower score means less estimated interference from neighboring networks. |
| Network Info | Connection displays the SSID, connection status, and RSSI. IP information displays the ESP32's IP address, gateway, and subnet mask. DNS information → Test DNS resolves example.com using the system resolver. The response may come from the cache. WiFi interface displays the board's MAC address and the access point's capabilities. Statistics includes connection duration, disconnections, reconnections, and RSSI. |
| Ping Monitor | Connect to Wi-Fi. Select the gateway, one of the external addresses, or enter an IPv4 address, such as 192.168.1.1. Enable Continuous before selecting the target. Graph displays the last 60 results, with points along the bottom representing timeouts. Exiting the graph returns to the measurement screen, while exiting the measurement itself stops it. ICMP may be blocked, so missing responses alone do not prove that there is no internet connection. |
| Port Monitor | Add your own device through Add device → name → IPv4. Then select Add service → name → known TCP port. Select the saved service → Check TCP or Live monitor. Each check opens and closes a single connection to the selected service. The history stores the last 12 results. Up to four devices and four services per device are supported. The check interval can be set to 15, 30, or 60 seconds. A successful connection confirms that TCP connections are accepted; the functionality of the actual application must be checked separately. |

The display shows up to four lines between the header and the control hints. The graph takes up two lines. The arrow buttons also work on information screens. Hold # to view long lines.

## 5. Settings

- WiFi settings — Wi-Fi radio control, connection, disconnection, saved profiles, and reconnection attempts. Each connection attempt is limited to 18 seconds. If the connection is lost and Reconnect is enabled, the next attempt starts after 20 seconds. Manually selecting Disconnect stops further attempts until a new connection is initiated or the board is restarted.
- Display — contrast, sleep timer, 180° rotation, inversion, and a test image. The OLED has no separate backlight.
- Buttons — debounce, hold duration, auto-repeat, and button testing. Hold * to exit the button test.
- System info — model, CPU cores, frequency, flash memory, free heap, uptime, and NVS status. To refresh the information, reopen the section or send R.
- Interface — diagnostics for addresses 0x3C and 0x3D, and a button event log.
- Storage — number of stored entries, deletion of history, network profiles, or devices. Measurement history is stored in RAM. Saved passwords and settings are stored in NVS without additional encryption. If an NVS error occurs, a warning appears on the display, and changes may only remain effective until the board is powered off.
- Restart reboots the board. Factory reset clears the application's settings namespace and reboots the board. Both actions require confirmation.

## 6. USB and diagnostics

I added diagnostics to the firmware because my display died during testing, and due to some circumstances, I had to wait around two weeks for a replacement... So I decided to keep it.

Open PlatformIO Monitor at 115200 baud and press EN if necessary. Press Enter after each command. A number selects an action, U and D move the cursor, # selects a line, 0 or * goes back, H opens the main menu, and R redraws the screen. To access Wi-Fi scanning, type 1, press Enter, then type 1 and press Enter again. When entering text, send the entire line or use /cancel to cancel. If the value starts with two forward slashes or matches /cancel, add an extra forward slash at the beginning.

The device can be controlled via USB even if the display is broken or missing.

### USB control commands

| Command | Action |
|---|---|
| U | Move up |
| D | Move down |
| # | Select item |
| 0 or * | Back |
| H | Main menu |
| R | Redraw screen |
| Item number | Open the selected item |
| /cancel | Cancel text input |

### Display diagnostics

Go to Settings → Interface → I2C diagnostics.

| Message | Meaning |
|---|---|
| ACK 0x3C | Device detected at address 0x3C |
| ACK 0x3D | Device detected at address 0x3D |
| No ACK 0x3C/0x3D | Device does not respond at either address |
| I2C init failed | I2C bus initialization failed |

To run the diagnostics again, select Probe again.

### Button diagnostics

Go to Settings → Buttons → Button test.

- DOWN — the button is pressed.
- free — the button is released.

If the button state does not change when pressed, check the corresponding GPIO connection, the quality of the contacts, and whether the button itself works.

Hold * to exit.

### Wi-Fi diagnostics

If the device cannot detect or connect to a network, check the following:

- Whether Wi-Fi is enabled in Settings → WiFi settings.
- Whether the access point operates on the 2.4 GHz band.
- Whether the entered password is correct.
- The RSSI signal strength.
- Whether the ESP32 has obtained an IP address.

==🔴WARNING!!!                                   ==
==🔴ESP32-WROOM-32 does not support 5 GHz Wi-Fi. ==

### System error diagnostics

Go to Settings → System info to view information about the device's current status.

If NVS errors occur, settings may not be saved after a restart. In this case, you can try using Factory reset.

==🔴WARNING!!! Factory reset deletes saved application settings, ==
==🔴Wi-Fi profiles, and added devices.                           ==

### Possible firmware upload issues

| Error | Possible solution |
|---|---|
| Wrong boot mode detected | Hold BOOT when Connecting... appears |
| Failed to connect to ESP32 | Check the USB cable, COM port, and upload mode |
| Access is denied | Close Serial Monitor and other programs using the COM port |
| COM port not detected | Check the CH340C driver and USB cable |
| Unreadable characters in the terminal | Set the baud rate to 115200 |
| Black screen after uploading | Release BOOT, press EN, and check I2C diagnostics |

Status: Completed / On Hold. The project is complete. Further development is temporarily on hold but may resume in the future.