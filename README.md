# onec-ordinary-forms

[![Candidate CI](https://github.com/OleksandrSorokin/onec-ordinary-forms/actions/workflows/choice-list-compat.yml/badge.svg?branch=uk-choice-captions)](https://github.com/OleksandrSorokin/onec-ordinary-forms/actions/workflows/choice-list-compat.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

`oof` преобразует обычные формы 1С в читаемый XML, модуль BSL и файлы ресурсов. Правьте форму в редакторе, сравнивайте изменения в Git и собирайте `Form.bin` из исходников. Для преобразования достаточно `oof`.

Форк расширяет поддержку обычных форм старых версий 1С/BAS и украинской локализации. [Изменения и совместимость](docs/legacy-compatibility.md) · [Локализация](docs/choice-list-localization.md).

## Быстрый старт

### Windows: установка

Скачайте Windows x64 ZIP из [Releases](https://github.com/OleksandrSorokin/onec-ordinary-forms/releases).
Сверьте SHA-256 по приложенному файлу контрольной суммы и распакуйте ZIP в отдельный каталог.
Внутри находятся `oof.exe`, `CANDIDATE.txt` (версия, commit и CI), `SHA256SUMS`,
схемы, документация и публичный минимальный пример.

```powershell
Get-Content .\CANDIDATE.txt
.\oof.exe --version
New-Item -ItemType Directory work\demo -Force | Out-Null
.\oof.exe build .\examples\fixtures\minimal\Form.xml .\work\demo\Form.bin --json
.\oof.exe dump .\work\demo\Form.bin .\work\demo\Form.xml --json
```

Ожидается `"ok":true` для обеих команд. Это независимый публичный пример,
а не подтверждение совместимости конкретной конфигурации.
Не загружайте собранные из реальной конфигурации формы в рабочую базу без
строгой проверки и повторной выгрузки на разрешённой тестовой платформе.

### Linux и сборка из исходников

[Сборки исходного проекта](https://github.com/mussolene/onec-ordinary-forms/releases)
не содержат исправления форка. Для воспроизводимой сборки используйте соответствующий тег выпуска.

Для сборки из исходников нужны компилятор C++20, CMake 3.20+, libxml2 2.14.6+, zlib и ICU 60+. Выполните команды из корня репозитория.
Если зависимости установлены через Homebrew, добавьте к первой команде `-DCMAKE_PREFIX_PATH="$(brew --prefix)/opt/libxml2;$(brew --prefix)/opt/icu4c"`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target oof
export PATH="$PWD/build/sidecars/onec-form-native:$PATH"
```

Попробуйте на форме из репозитория.

```sh
mkdir -p work/demo
oof build examples/fixtures/minimal/Form.xml work/demo/Form.bin
oof dump work/demo/Form.bin work/demo/Form.xml
```

Измените `Caption` в `work/demo/Form.xml` и соберите результат.

```sh
oof build work/demo/Form.xml work/demo/Result.bin
```

## Работа с формой из 1С

1. Выгрузите конфигурацию, обработку или отчёт в файлы в конфигураторе. Найдите `Form.bin` обычной формы в каталоге `Ext`.
2. Выполните `oof dump input/Form.bin work/Form.xml`, подставив путь к форме в выгрузке. `oof` автоматически найдёт метаданные, если форма лежит на штатном пути внутри выгрузки конфигурации.
3. Правьте `work/Form.xml` и при необходимости `work/Form/Module.bsl`. Храните XML, модуль и созданные `oof` файлы ресурсов вместе.
4. Выполните `oof build work/Form.xml work/Result.bin`. В копии выгрузки замените исходный `Ext/Form.bin` собранным файлом и загрузите её в конфигуратор.
5. Повторно выгрузите форму в конфигураторе и сравните её исходники. Это проверяет, что платформа приняла правку и сохранила остальные свойства.

Если форма лежит отдельно и для разбора привязок нужны метаданные, передайте корень файловой выгрузки через `oof dump input/Form.bin work/Form.xml --metadata work/configuration`. Держите `Form.xml` и соседний каталог `Form/` вместе при переносе и коммите.

## Работа со всей выгрузкой

Те же команды принимают каталог. Укажите два новых выходных каталога рядом с исходной выгрузкой.

```sh
oof dump work/platform-tree work/source-tree
# Отредактируйте исходники в work/source-tree.
oof build work/source-tree work/rebuilt-tree
```

`oof` сохраняет относительные пути. Управляемые формы и остальные файлы выгрузки копируются как есть. Готовое дерево можно загрузить в конфигуратор. Если какая-либо форма не преобразована полностью, команда сообщает её путь и не публикует выходное дерево. Добавьте `--json`, чтобы получить число обработанных и сбойных форм.

Для рабочего цикла используйте строгий режим по умолчанию. `--draft` сохраняет доступную часть формы для диагностики, поэтому черновой пакет может содержать меньше свойств и элементов, чем исходный BIN. Поддержка ActiveX ограничена проверенными классами и свойствами. [Область проверки и ограничения](docs/repository-target-state.md)

## Документация

- [Как форма преобразуется между BIN, моделью и XML](docs/architecture.md)
- [Схемы и структура пакета](docs/ordinary-form-target-contract.md#пакет-и-граница-продукта)
- [Сборка, параметры CLI и проверка в конфигураторе](docs/development.md)
- [Поддержка форм и результаты проверки корпуса](docs/repository-target-state.md)

Проект основан на [onec-ordinary-forms](https://github.com/mussolene/onec-ordinary-forms). [Лицензия MIT](LICENSE)
