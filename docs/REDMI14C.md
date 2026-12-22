# Целевая платформа: Redmi 14C

Этот форк ориентирован на Xiaomi Redmi 14C, MediaTek MT6769, Mali-G52 MC2, Android 16 и ARM64. Пакет остаётся экспериментальным: загрузка драйвера и запуск тестовой игры подтверждены, но корректность изображения и производительность пока неприемлемы.

**Полная дорожная карта:** [ROADMAP-REDMI14C.md](ROADMAP-REDMI14C.md). Она задаёт этапы, тестовые ворота, критерии выпуска и журнал инженерных решений.

## Подтверждённые характеристики устройства

- Android 16 / SDK 36, vendor API 35, kernel 6.6.118-android15, страницы 4 KiB.
- В Termux обнаружены MediaTek dma-heap nodes; `/dev/ion` не виден.
- Runtime PanVK сообщает kbase UAPI **11.46** и atom stride **56 байт**.
- GPU product ID и доступ процесса Winlator к `/dev/mali0` требуют отдельного подтверждения. Ограничения Termux не доказывают отсутствие доступа у Winlator.
- Не форсировать 72-byte compatibility fallback: он предназначен для другого ABI failure и не соответствует текущему сообщению Redmi.
- Build label — только метаданные, не переключатель ABI: `MT6769-kernel-6.6.118-uapi-11.46`.

## Пакет Winlator

Интеграция WCP добавляет собственный PanVK content type, ограничивает путь полезной нагрузки распакованным WCP-каталогом, устанавливает внутренний ZIP через ограниченный AdrenoTools importer и добавляет драйвер в селекторы Graphics Driver и Renderer Driver. При ошибке установки выполняется откат.

Сборка выполняется скриптами `scripts/build-redmi14c.sh` и `scripts/package-winlator-wcp.sh`. Перед выпуском проверять WCP manifest, inner ZIP, driver ID, versionName/versionCode, ELF ABI, зависимости и SHA-256. Увеличение версии само по себе не является оптимизацией или основанием для установки пакета.

## История тестирования на Redmi 14C

### Vulkan renderer

Первый установленный пакет подтвердил загрузку ICD и позволил тестовой игре пройти дальше меню, но появились зелёные артефакты. Потребление памяти достигало примерно **85%**, интерфейс Android становился крайне медленным.

### EGL renderer

Контролируемый тест выполнялся с DXVK 1.12.0, Sarek, VKD3D выключен и PanVK выбран как драйвер. Игра продвинулась дальше, но скорость составляла примерно **2 FPS**; память достигала около **86%**, системный интерфейс оставался отзывчивым. Игра была закрыта штатно. В соответствующем логе не обнаружены FORTIFY destroyed-mutex, явный Vulkan OOM, GPU hang или shader compiler failure.

В логе были частые DXVK warnings о неподдерживаемом `D3D11_RESOURCE_MISC_SHARED_KEYEDMUTEX` и неизвестных `QueryInterface`. Это направления расследования, но не доказанная причина артефактов.

## Текущее техническое состояние

1. **SSBO:** 16-byte bounded-load vectorizer из patch 0034 выключен по умолчанию для Redmi; `PANVK_V7_SSBO_VEC=1` — отдельный opt-in. Branchless bounded-load lowering также opt-in до проверки на G52.
2. **Очередь/JM:** patch 0079 WIP; submit batching и nonblocking Kbase event reads не прошли целевой CTS/stress на Redmi и остаются выключенными по умолчанию.
3. **Форматы/текстуры:** требуется проверить BCn, format advertisement, image copies, layout transitions и imported buffer layouts на реальных возможностях G52.
4. **D3D11 sharing:** keyed mutex и interface-query paths требуют воспроизводимого теста; warnings не считать установленной причиной.
5. **Оптимизации G76/G72:** не переносить их статус на G52 без независимой проверки.
6. **IDVS:** доступен как отдельный opt-in; должен проверяться отдельно от overlap и других оптимизаций.
7. **Память:** необходимо выяснить причину прежнего пика 85–86%; не ограничивать heap наугад.

## Валидационные ворота

1. Воспроизводимая сборка ARM64; проверка shared library, AdrenoTools ZIP и Winlator WCP.
2. Проверка WCP import и выбора драйвера в Winlator.
3. Runtime device identification, kbase ABI, memory heaps, swapchain и present.
4. Минимальные rendering/readback probes, buffer bounds, map/flush, texture-format и shader tests.
5. PanProbe и Vulkan CTS smoke/regression subsets на самом Redmi 14C.
6. Отдельная проверка 32-bit и 64-bit workloads; MediaTek wrapper path может требовать `WRAPPER_RESOURCE_TYPE=opaque`.
7. DXVK проверять последовательно: Sarek/1.12 baseline, затем 2.4.1, 2.7.1 и 3.2.
8. Длительные тесты, циклы запуска/закрытия и проверка Android UI responsiveness.

Подробные сценарии, критерии принятия и план оптимизаций находятся в [дорожной карте](ROADMAP-REDMI14C.md). Общие тестовые инструменты и методики описаны в [TESTS.md](TESTS.md) и [CTS.md](CTS.md).

## Статус

**Текущий результат не пригоден для повседневного использования:** зелёные артефакты сохраняются, а EGL тест показывает около 2 FPS. Redmi-специфичный полный CTS pass и полноценная DXVK compatibility matrix не установлены.

Текущий приоритет — аудит этапов 0–4: воспроизводимая база, аппаратная идентификация, память/import, синхронизация/present и локализация артефактов на минимальных Vulkan тестах. Следующий пакет должен быть диагностическим и проверять конкретную гипотезу, а не просто содержать новую версию.