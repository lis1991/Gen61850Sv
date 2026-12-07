# Gen61850Sv — генератор и приемник SV потоков IEC 61850-9-2LE

IEC 61850-9-2LE Software Generator — инструмент для генерации и контроля
потоков дискретизированных значений (Sampled Values) по стандарту
IEC 61850-9-2LE. Работает под Windows и Linux. Интерфейс — русский/английский.
Распространяется по лицензии Apache 2.0.

Данный репозиторий — активный форк оригинального проекта. Оригинальный код
устарел и имел проблемы совместимости с современными ОС (Windows 10/11,
Visual Studio 2022, новые драйверы Npcap). Цель форка — сохранить проект
рабочим: совместимость со сборкой VS2022 + Qt 5.12, корректная работа с
Wi-Fi-адаптерами, понятная индикация состояний и аккуратная компоновка GUI.

> **Уважение к оригиналу.** Спасибо автору оригинального проекта за полезный
> инструмент. Форк создан исключительно с целью сохранить его актуальность
> для инженерного сообщества.

---

## Возможности

- **Генератор потоков 9-2LE** — 4 напряжения (Ua, Ub, Uc, Un) и 4 тока
  (Ia, Ib, Ic, In) с раздельными амплитудами и фазами, регулируемая частота,
  дискретный бит; выбор MAC-адреса назначения и Stream ID.
- **Формы сигнала** — синусоида, треугольник, меандр, пила и произвольная
  форма, задаваемая гармониками (амплитуды и фазы редактируются в таблице;
  профили сохраняются в `_shape.sgl`).
- **Регистратор** — контроль и декодирование SV-потока на любом сетевом
  порту с выводом осциллограмм (модуль декодирования не самый быстрый,
  но рабочий).
- **Несколько каналов** — вкладки слева: «Канал 1», «Канал 2», … (кнопка «+»,
  переименование двойным кликом, закрытие крестиком). У каждого канала свои
  параметры генерации, регистратора и графиков; всё сохраняется в ini.
- **Индикация состояний** — кнопка «Запустить/Остановить» переключается
  мгновенно, рядом цветная метка: зелёная «ГЕНЕРАЦИЯ ИДЁТ / ИДЁТ ЗАПИСЬ»,
  серая «Остановлен», красная «Ошибка» с окном и причиной.
- **Виртуальная клавиатура** — готов к работе на устройствах с сенсорным
  экраном.
- **Управление по сети (SCPI)** — TCP-порт 5025 (см. таблицу ниже).
- **Локализация** — русский и английский (`GenSV_ru.ts`, `GenSV_en.ts`).

## Сборка

### Windows (основная)

- Visual Studio 2022 (набор инструментов **v141**), Qt **5.12.12**
  (`msvc2017_64`) + расширение **Qt Visual Studio Tools** (в проекте
  используется Qt/Qt MsBuild: `QtInstall`, `QtModules`).
- Сторонние зависимости уже в репозитории: **qwt** (`qwt/`), заголовки и
  библиотеки **Npcap SDK** (`npcap/`), заголовки **GSL**
  (`third_party/gsl/include`). Дополнительно линкуется системная
  `Iphlpapi.lib`.
- Варианты сборки:
  - `GenSV.sln` → конфигурация **Release / x64** (или `msbuild GenSV.sln
    /p:Configuration=Release /p:Platform=x64`);
  - Qt Creator: открыть `GenSV.pro` (файл проекта поддерживает и qmake).
- **CI:** GitHub Actions → «Build and Release Gen61850Sv» — ручной запуск
  (`workflow_dispatch`), опционально с тегом релиза; артефакт публикуется в
  Releases.

### Linux

```bash
sudo apt install qtbase5-dev libpcap-dev libqwt-qt5-dev
qmake GenSV.pro && make
```

## Запуск и настройка

1. Установите **Npcap** (в режиме совместимости с WinPcap) — он нужен для
   генерации и регистрации. Без него программа запустится, но при старте
   покажет окно с точной причиной ошибки.
2. Положите `settings.ini` рядом с `GenSv.exe` (пример — `settings.ini` в
   репозитории). Минимально необходимые ключи в секции `[generator]`:
   - `macFront`, `macRear` — MAC-адреса «передней» и «задней» панелей
     (особенность оригинального встроенного ПО, без них генерация/захват не
     работают);
   - `frontName`, `rearName` — их отображаемые имена;
   - `destinationMac`, `genStreamId`, `captureStreamId` — адресат и
     идентификаторы потоков;
   - амплитуды/фазы/частота (`signalAmplitude*`, `signalPhase*`,
     `signalFrequency`) и форма (`signalShape`).
   Конфигурации каналов (`title` и полный набор параметров каждого) программа
   дописывает в ini сама при закрытии/изменениях.
3. Профили произвольной формы сигнала — файл `_shape.sgl`.

## Управление по сети (SCPI, TCP-порт 5025)

Команды применяются к **активному** каналу. Разделитель команд — `;` или
перевод строки; регистр не важен.

| Команда | Действие |
| --- | --- |
| `*IDN?` | ответ вида `IEC61850-9.2LE Generator, GenDv, 00006, <версия>` |
| `:SET U <значение>` | размах напряжения (Vpp) |
| `:SET I <значение>` | размах тока (Ipp) |
| `:SET F <значение>` | частота сигнала |
| `:SET PHI <значение>` | фаза |

Неизвестная команда возвращается в сокет строкой
`Unknown command "<команда>"`.

## Документация

- `_documentation/RU/IEC61850-9.2LE Software Generator Overview.pdf` — обзор
  возможностей и работы с программой (русский).

## Что исправлено в этом форке

Подробности и чек-лист проверки — в [CHANGES_README.md](CHANGES_README.md).

1. **Индикация состояния генератора и регистратора** — мгновенное
   переключение кнопок, цветные метки, окна с причиной ошибки запуска
   (раньше ошибки уходили только в `qDebug()` и клик по кнопке выглядел как
   «ничего не произошло»).
2. **Запуск на Wi-Fi** — адаптер Npcap теперь находится по MAC через
   `GetAdaptersAddresses` (GUID), а не по имени Qt: исчезла ошибка
   «Адаптер Npcap для интерфейса wireless_32768 не найден».
3–4. **Компоновка GUI** — ограничение ширины полей ввода и перевод
   содержимого scroll area на `CScrollContents` (ширина всегда по вьюпорту):
   устранены распирание вкладок и горизонтальная прокрутка на всех вкладках
   каналов, кроме первого.

## Лицензия

Apache 2.0 — см. [LICENSE.txt](LICENSE.txt).

Это не промышленный код, а удобный инструмент для манипуляций с
IEC 61850-9-2LE: в нём немало кода в стиле C и исторических решений
(наследие встроенного ПО), поэтому некоторые настройки выглядят странно.

---

# Gen61850Sv — IEC 61850-9-2LE Sampled Values generator / capture (EN)

IEC 61850-9-2LE Software Generator — a tool for generating and inspecting
IEC 61850-9-2LE Sampled Values streams. Runs on Windows and Linux, UI is
available in Russian and English. Distributed under the Apache 2.0 license.

This repository is an active fork of the original project. The original code
is outdated and has compatibility problems on modern systems (Windows 10/11,
Visual Studio 2022, recent Npcap drivers). The goal of this fork is to keep
the tool alive: VS2022 + Qt 5.12 builds, Wi-Fi adapter support, clear run-state
indication and a sane GUI layout.

> **Respect to the original:** thanks to the original author for creating this
> useful tool. This fork exists solely to keep it relevant for the engineering
> community.

## Features

- **9-2LE stream generator** — 4 voltages (Ua, Ub, Uc, Un) and 4 currents
  (Ia, Ib, Ic, In) with individual amplitudes and phases, adjustable
  frequency, a discrete bit, destination MAC and Stream ID selection.
- **Waveforms** — sine, triangle, meander, sawtooth and arbitrary waveforms
  defined by harmonic amplitudes/phases (profiles stored in `_shape.sgl`).
- **Capture / decoder** — inspect and decode an SV stream on any network
  port and view the oscillograms (the decoder is not the fastest, but it
  works).
- **Multiple channels** — tabs on the left: add with «+», rename by double
  click, close with a cross. Each channel has its own generator/capture
  parameters; everything is persisted to the ini file.
- **Run-state indication** — start/stop buttons switch instantly, next to a
  colored label (green «running», gray «stopped», red «error» with a message
  box explaining the cause).
- **Virtual keyboard** — ready for touchscreen devices.
- **Network control (SCPI)** — TCP port 5025 (see the table above).
- **Localization** — Russian and English.

## Build

### Windows (primary)

- Visual Studio 2022 (**v141** toolset), Qt **5.12.12** (`msvc2017_64`) with
  the Qt Visual Studio Tools extension (the project uses Qt/Qt MsBuild).
- Third-party dependencies are in the repository: **qwt** (`qwt/`), **Npcap
  SDK** headers and libs (`npcap/`), **GSL** headers
  (`third_party/gsl/include`); the system `Iphlpapi.lib` is linked as well.
- Either build `GenSV.sln` (Release / x64) or open `GenSV.pro` in Qt Creator.
- **CI:** GitHub Actions workflow «Build and Release Gen61850Sv», manual
  dispatch with an optional release tag; the artifact is published to
  Releases.

### Linux

```bash
sudo apt install qtbase5-dev libpcap-dev libqwt-qt5-dev
qmake GenSV.pro && make
```

## Running and configuration

1. Install **Npcap** (with WinPcap compatibility mode) — generation and
   capture require it. Without it the application starts, but shows a message
   box with the exact failure reason.
2. Keep `settings.ini` next to `GenSv.exe` (a sample is in the repository).
   The essential `[generator]` keys: `macFront` / `macRear` (required by the
   original embedded-software heritage), `frontName` / `rearName`,
   `destinationMac`, `genStreamId`, `captureStreamId`, the
   `signalAmplitude*` / `signalPhase*` / `signalFrequency` values and
   `signalShape`. Channel configurations are appended to the ini
   automatically.
3. Arbitrary waveform profiles live in `_shape.sgl`.

## SCPI control (TCP port 5025)

Commands apply to the **active** channel; `;` or newline separates commands;
case-insensitive. `*IDN?` answers `IEC61850-9.2LE Generator, GenDv, 00006,
<version>`; `:SET U|I|F|PHI <value>` sets Vpp, Ipp, frequency or phase.
Unknown commands are echoed back as `Unknown command "<cmd>"`.

## What this fork fixes

See [CHANGES_README.md](CHANGES_README.md) for details and a test checklist:
run-state indication with error message boxes; Wi-Fi adapter resolution by MAC
via `GetAdaptersAddresses` (fixes «Адаптер Npcap для интерфейса wireless_32768
не найден»); GUI layout fixes (input width caps and `CScrollContents`) that
remove the horizontal scrollbar on all tabs of every channel but the first.

## Documentation

`_documentation/RU/IEC61850-9.2LE Software Generator Overview.pdf`
(Russian overview of the tool).

## License

Apache 2.0 — see [LICENSE.txt](LICENSE.txt). This is not production-grade
code but a handy tool for IEC 61850-9-2LE manipulations; it still carries
C-style code and embedded-software heritage, so some settings look odd.
