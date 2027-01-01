# Глас на Windows и macOS

Порты используют то же окно, редактор, языковой пакет и движок TinyASR, что и Linux.
Запись с устройства по умолчанию и чтение WAV, FLAC и MP3 обеспечивает miniaudio.
Глас работает локально. Для обычной диктовки сетевой доступ не требуется.

| | Windows | macOS |
|---|---|---|
| Целевая система | Windows 11 x64 | macOS 15, Apple Silicon |
| Запуск | Распакуйте весь ZIP в отдельную папку и откройте glas.exe | Распакуйте ZIP и откройте glas.app |
| Начать и остановить | Ctrl + Alt + V | Control + Option + V |
| Вставить из буфера | Ctrl + V | Command + V |

Разрешите доступ к микрофону при первом запросе. Если сочетание уже занято,
используйте кнопку в окне. Автовставка через портал KDE доступна только в Linux.
Если большое аудио содержит конфиденциальную информацию, проверьте настройки истории буфера обмена.
Приложение не подписано сертификатом издателя, сборка macOS не проходила нотариальную проверку Apple.
Системные политики могут блокировать запуск.

## Сборка

Нужны Git, CMake 3.22+, стабильный Rust с поддержкой edition 2024 и Qt 6.8.3 Widgets.
На Windows используйте Visual Studio 2022 с C++ и Qt MSVC x64. На macOS установите
Xcode Command Line Tools и Qt для macOS. Запускайте команды в окружении с Qt в PATH.

```bash
git clone https://github.com/rivasuperhero/glas.git
cd glas
git clone --filter=blob:none --sparse https://github.com/dkaraush/tinyasr.git engine
git -C engine sparse-checkout set src include
git -C engine checkout 388ffb2eb7d3ba39d9c6b39272f2d6a47b1dc454
cargo build --manifest-path engine/Cargo.toml --release --features c-api
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 3
```

Скопируйте glas.svg и каталог models из дистрибутива в build/Release на Windows
или build/glas.app/Contents/Resources на macOS. Для воспроизводимой упаковки с
загрузкой моделей, проверкой SHA-256 и тестом CLI см. [сценарий сборки](../.github/workflows/ports.yml).
Образец речи загружается только в CI и в дистрибутив не входит.
