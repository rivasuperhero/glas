<div align="center">
<img src="docs/banner.svg" width="100%" alt="Глас · Glas — локальная диктовка">


**Говорите, пока курсор остаётся в нужном приложении.**  
Локальная диктовка на русском, английском и украинском с [TinyASR](https://huggingface.co/TelegramMessenger/TinyASR).

[![Release](https://img.shields.io/github/v/release/rivasuperhero/glas?color=38b994&label=download)](https://github.com/rivasuperhero/glas/releases)
[![License](https://img.shields.io/badge/license-Apache_2.0-496c91)](LICENSE)
![CPU](https://img.shields.io/badge/inference-CPU-167864)

[Скачать](https://github.com/rivasuperhero/glas/releases) · [Установка](docs/linux.md) · [История версий](CHANGELOG.md) · [Сообщить об ошибке](https://github.com/rivasuperhero/glas/issues)

<img src="docs/preview.png" width="540" alt="Окно диктовки с редактором текста и выбором языка">
</div>

## Выберите платформу

| Платформа | Статус | Диктовка |
|---|---|---|
| [Arch Linux · KDE Plasma 6](docs/linux.md) | [Стабильный выпуск](https://github.com/rivasuperhero/glas/releases/tag/v0.1.0) | Meta + Alt + V |
| [Windows x64](docs/ports.md) | Предварительная версия | Ctrl + Alt + V |
| [macOS · Apple Silicon](docs/ports.md) | Предварительная версия | Control + Option + V |

[Сборки Windows и macOS](https://github.com/rivasuperhero/glas/releases/tag/v0.2.0-beta.1) · [Результаты тестов](https://github.com/rivasuperhero/glas/actions/workflows/ports.yml)

**Размер пакетов** с моделями, без системных зависимостей

| Скачать | Архив | После распаковки |
|---|---:|---:|
| [Linux x86_64](https://github.com/rivasuperhero/glas/releases/download/v0.1.0/glas-0.1.0-arch-x86_64.tar.gz) | 34,8 МиБ | 42 МиБ |
| [Windows x64](https://github.com/rivasuperhero/glas/releases/download/v0.2.0-beta.1/glas-windows-x64.zip) | 54,6 МиБ | 91,1 МиБ |
| [macOS arm64](https://github.com/rivasuperhero/glas/releases/download/v0.2.0-beta.1/glas-macos-arm64.zip) | 54,0 МиБ | 88,3 МиБ |

[Тесты Windows и macOS](https://github.com/rivasuperhero/glas/actions/runs/53065478294) проверяют сборку и распознавание WAV. Доступ к микрофону и горячие клавиши на этих платформах ещё требуют ручной проверки. Бета-сборки без сертификата издателя.

## От голоса к тексту

1. Выберите язык и поставьте курсор в редактор или чат.
2. Нажмите <kbd>Meta</kbd> + <kbd>Alt</kbd> + <kbd>V</kbd> в KDE и говорите.
3. Повторите сочетание и вставьте текст через <kbd>Ctrl</kbd> + <kbd>V</kbd>.

В окне Гласа виден черновик. После остановки модель уточняет результат.
Добавьте в настройках имена и термины для подсказки модели.
Для автовставки в KDE разрешите ввод с клавиатуры через системный диалог.
При включённой автовставке текст попадёт в активное окно. Проверьте фокус перед остановкой записи.

**Приватность.** Распознавание работает без сети, аккаунта и API-ключа.
Приложение хранит настройки и подсказки. Истории диктовок в нём нет.
Системный менеджер буфера обмена может сохранять текст.

## Linux · KDE Plasma 6

Скачайте архив для Arch Linux x86_64 из [последнего выпуска](https://github.com/rivasuperhero/glas/releases/latest).
Внутри уже есть модели. Установите зависимости, распакуйте архив и выполните команды из его каталога.

```bash
sudo pacman -S --needed qt6-base qt6-svg kglobalaccel pipewire-audio libsndfile libsamplerate xdg-desktop-portal-kde
./install.sh
./build/glas
```

[Сборка из исходников и удаление](docs/linux.md) · [Проверка SHA-256](https://github.com/rivasuperhero/glas/releases)

### Расшифровка файла

Откройте аудио в окне приложения или сохраните результат из терминала.

```bash
./build/glas --file ru interview.wav > interview.txt
./build/glas --file en meeting.mp3
./build/glas --file uk memo.flac
```

## Системные требования и замеры

| Ресурс | Ориентир для Linux |
|---|---|
| Процессор | x86_64, рекомендуется 4 потока. Видеокарта для распознавания не требуется |
| Память | Рекомендуем оставить 512 МиБ свободными для приложения |
| Диск | 38,6 МиБ для моделей и 2,6 МиБ для исполняемого файла. Выделите 50 МиБ после распаковки без системных библиотек |
| Запись | Микрофон и PipeWire. Для файлов микрофон не нужен |
| Сеть | Для загрузки пакета или первой сборки |

**Как измеряли.** Arch Linux, AMD Ryzen 7 5700X3D, 4 потока TinyASR.
Пять запусков CLI с загрузкой модели на [английской записи длительностью 11 с](https://github.com/ggml-org/whisper.cpp/blob/master/samples/jfk.wav).
Доступ к ядрам ограничивали через `taskset`, число потоков движка оставалось одинаковым.

| Доступно процессу | Медиана | Скорость относительно реального времени | Пиковая RSS |
|---|---:|---:|---:|
| Без ограничения | 2,283 с | 4,82× | 105,2 МиБ |
| Два физических ядра | 3,107 с | 3,54× | 104,8 МиБ |
| Одно ядро | 5,597 с | 1,97× | 106,7 МиБ |

В запущенном графическом приложении отдельно наблюдалось около 199 МиБ RSS.
Это ориентиры для одной машины. Минимальный процессор и объём памяти всей системы не тестировались.

Повторить на Linux можно командой `python tools/bench.py sample.wav en` из корня проекта.

## Лицензия и благодарности

Код Гласа опубликован под [Apache License 2.0](LICENSE).
[Движок TinyASR](https://github.com/dkaraush/tinyasr) и пакет en-ru-uk распространяются под Apache 2.0,
[Silero VAD](docs/Silero-LICENSE) — под MIT. Сведения о компонентах собраны в [NOTICE](NOTICE).
Глас — независимый проект, вдохновлённый [FluidVoice](https://github.com/altic-dev/FluidVoice).
