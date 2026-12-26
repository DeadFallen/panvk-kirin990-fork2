# Дорожная карта PanVK для Redmi 14C

**Целевая платформа:** Xiaomi Redmi 14C, MediaTek MT6769, Mali-G52 MC2 (Bifrost v7), Android 16, ARM64, kernel 6.6.118-android15, kbase UAPI 11.46, JM atom stride 56 байт.  
**Ветка:** `redmi14c-dev`  
**Назначение:** отдельный пользовательский Vulkan-драйвер для приложений с AdrenoTools/WCP. Системный драйвер Android, `/vendor`, ядро и прошивка не заменяются.

## 1. Цель и критерии успеха

Получить пригодный для повседневного использования PanVK на Redmi 14C: корректный рендеринг, отсутствие GPU hang/device lost и утечек, приемлемая производительность, предсказуемое потребление памяти и работа под продолжительной нагрузкой.

Производительность и стабильность — равные обязательные требования. Изменение не принимается, если ускорение сопровождается регрессией корректности, ростом риска зависания, чрезмерным расходом памяти или ухудшением длительной стабильности.

### Обязательные критерии выпуска

- Драйвер корректно загружается именно как PanVK; устройство и ABI определяются ожидаемо.
- Vulkan instance/device, очереди, память, синхронизация, Android WSI, swapchain и present проходят целевые проверки.
- Нет необъяснённых зелёных/чёрных артефактов, повреждения текстур, неверных readback-результатов и GPU faults.
- Базовые PanProbe и выбранные Vulkan CTS наборы проходят на самом Redmi 14C; результаты G76/G72 не засчитываются как тест G52.
- DXVK-профили проверяются последовательно: Sarek/DXVK 1.12 как диагностическая база, затем 2.4.1, 2.7.1 и только после этого 3.2.
- 32- и 64-битные сценарии проверяются отдельно.
- Нет критических регрессий в повторных прогонах и длительном тесте.
- WCP/ZIP/.so проверены по структуре, ABI, метаданным и SHA-256; в отчёте указаны исходный commit и конфигурация сборки.

## 2. Текущее исходное состояние

### Подтверждено на Redmi 14C

- PanVK загружался в Winlator и запускал тестовую игру в Vulkan-режиме.
- В предыдущем Vulkan-тесте наблюдались зелёные артефакты и потребление памяти около 85%; интерфейс Android становился крайне медленным.
- В отдельном тесте с EGL renderer, DXVK 1.12.0, Sarek и отключённым VKD3D игра продвигалась дальше, но скорость составляла около 2 FPS; память около 86%, системный интерфейс оставался отзывчивым.
- В журнале отмечены предупреждения DXVK о `D3D11_RESOURCE_MISC_SHARED_KEYEDMUTEX` и неизвестных `QueryInterface`. Это направления расследования, не доказанная причина артефактов.
- Runtime сообщает kbase UAPI 11.46 и JM atom stride 56 байт. Huawei fallback на 72 байта не включать.
- Redmi-специфичный полный CTS pass и подтверждённый профиль DXVK пока отсутствуют.

### Что нельзя считать доказанным

- Результаты Mali-G76 MC16 и Mali-G72 MP3 не доказывают корректность или скорость на Mali-G52 MC2.
- Успешная сборка CI не доказывает runtime-корректность.
- Успешный запуск игры не доказывает корректность рендеринга.
- Предупреждения Wine/DXVK сами по себе не доказывают, что ошибка находится вне PanVK.
- Предыдущие артефакты нельзя автоматически приписывать ни PanVK, ни Wine без контрольных тестов и сопоставления логов.

## 3. Этапы работ

Статусы: **Не начат**, **В работе**, **Ожидает теста**, **Завершён**, **Заблокирован**. Статус меняется только при наличии проверяемого результата.

### Этап 0. Инвентаризация и воспроизводимая база

- Зафиксировать commit Mesa/base/patches, toolchain, Meson options, NDK, параметры сборки и контрольные суммы артефактов.
- Проверить скрипты подготовки дерева, применения патчей, сборки и упаковки WCP; исключить тихое пропускание/повторное применение патчей.
- Проверить соответствие WCP manifest, inner AdrenoTools ZIP, driver ID, versionName/versionCode, библиотек и архитектуры.
- Сохранить чистую базовую конфигурацию окружения и список активных переменных.
- Установить неизменяемый baseline для всех последующих A/B сравнений.

**Выход:** воспроизводимая сборка и отчёт о составе пакета. Сборка выполняется только при проверке конкретной цели.

### Этап 1. Инициализация Vulkan и аппаратная идентификация

- Проверить ICD entry points, instance/device creation, физическое устройство, GPU ID, revision, кэширование свойств и feature/extension chain.
- Сопоставить заявленные лимиты с реальным Mali-G52 и kernel UAPI 11.46.
- Проверить доступ к kbase через процесс приложения, не делать выводов только по Termux permissions.
- Проверить JM atom layout 56 байт, ioctl и mmap ABI, dma-heap, dma-buf import/export.
- Убедиться, что fallback-ветви для Huawei/Samsung не активируются на Redmi без соответствующего признака.

**Выход:** отчёт о фактической конфигурации устройства и отсутствие ABI-ошибок.

### Этап 2. Память и Android interop

- Проверить типы VkDeviceMemory, map/unmap, flush/invalidate, coherent/non-coherent, cache maintenance и placed maps.
- Проверить dma-buf импорт, AHardwareBuffer/native buffer, gralloc metadata и linear/AFBC modifier handling.
- Проверить размеры, выравнивание, stride, offsets, planes и lifetime импортированных ресурсов.
- Отдельно проверить MediaTek `vkMapMemory2EXT failed: -5` и необходимость `WRAPPER_RESOURCE_TYPE=opaque`; это может быть проблемой wrapper и не должно маскироваться патчем драйвера.
- Измерить committed/allocated/resident память, поведение heap budget и освобождение ресурсов после закрытия приложения.
- Исследовать причину прежнего расхода памяти 85–86%; не ограничивать heap вслепую, пока не понятны аллокации и реальный запас.

**Выход:** корректные тесты памяти и импорта, отсутствие утечек и безопасный бюджет памяти.

### Этап 3. Синхронизация, JM и present

- Проверить queue submit, atom dependencies, fences, semaphores, sync_fd import/export и event polling.
- Проверить отсутствие потерянных wakeups, deadlock, use-after-free и преждевременного освобождения BO.
- Сопоставить Android WSI, acquire/present, swapchain image ownership, release fences и compositor path.
- Измерить CPU wait, submit-to-done, queue depth и GPU idle gaps.
- Патч 0079 (submit batching и nonblocking Kbase event reads) оставить выключенным до отдельных доказательных A/B и CTS. Проверять каждый флаг отдельно.

**Выход:** корректная синхронизация под нагрузкой, стабильный present и измеримый baseline очереди.

### Этап 4. Корректность рендеринга и форматов

- Создать минимальные тесты clear, triangle, blending, depth/stencil, MSAA, resolve, scissor, viewport, render pass/dynamic rendering.
- Проверить BCn decode, texture upload/copy, image layout transitions, swizzle, sRGB, compressed formats и format feature advertisement.
- Проверить AHB/native buffer sampling, imageStore и readback с контрольными шаблонами.
- Проверить robustBufferAccess2, null descriptors, SSBO bounds, storage images и descriptor updates.
- Локализовать зелёные артефакты через простые тесты, shader dumps, SPIR-V replay и GPU job history.
- Проверить keyed mutex / shared resource сценарии и QueryInterface на уровне приложения, но не считать предупреждения причиной до воспроизведения.

**Выход:** воспроизводимые корректные изображения и readback; артефакты локализованы или устранены.

### Этап 5. Shader compiler и SSBO

Проверять на host drm-shim/ASan/NIR validation, затем на устройстве:

- базовую компиляцию vertex/fragment/compute и сложных DXVK shader patterns;
- robust SSBO guarded path как эталон;
- patch 0034 16-byte vectorizer — отдельный opt-in тест с граничными смещениями, длинами, выравниванием и sentinel-значениями;
- branchless bounded-load lowering — отдельный opt-in тест;
- CSEL fusion и vertex storage-load hoisting — независимые A/B, CTS и shader replay;
- register pressure, spills, occupancy, compile time и размер кода.

Ни vectorizer, ни branchless path, ни G76-измеренные shader оптимизации не включать по умолчанию до подтверждения на G52.

**Выход:** список безопасных оптимизаций компилятора с тестами и измерениями.

### Этап 6. JM draw path и IDVS

- Сначала изучить условия включения IDVS на v7 и все связанные пути descriptor copy, index range helpers и batch dependencies.
- Проверить IDVS на G52 в изолированном профиле `PANVK_V7_IDVS=1`; сравнить с baseline по корректности, FPS, GPU time, draw throughput и памяти.
- При обнаружении регрессии отключить и локализовать конкретный путь.
- Только после успешного IDVS отдельно тестировать overlap (`PANVK_IDVS_OVERLAP` / соответствующий runtime knob) и зависимости tiler/fragment.
- Проверить indexed/non-indexed, direct/indirect draws, index types, large draws, vertex pulling и draws без IDVS.
- Не переносить G76 результаты IDVS/overlap на G52 автоматически.

**Выход:** подтверждённый выигрыш без flicker, пропавших draw calls, stale descriptors и GPU faults.

### Этап 7. DXVK и Winlator workloads

Тестировать драйвер в неизменяемом контейнере и фиксированной сцене:

1. PanVK diagnostic probes и базовый Vulkan workload.
2. DXVK-Sarek / 1.12.0 — воспроизводимая исходная точка.
3. DXVK 2.4.1.
4. DXVK 2.7.1.
5. DXVK 3.2 — только если предыдущие профили стабильны.

Для каждого профиля фиксировать: запуск, время до меню, корректность кадра, FPS/frametime, RAM, GPU/CPU нагрузку, ошибки, логи и поведение после 15–30 минут. Проверить 32-bit и 64-bit отдельно. VKD3D включать только отдельным этапом после D3D11 baseline.

**Выход:** матрица совместимости и понятные ограничения по версиям DXVK.

### Этап 8. Производительность и память

Оптимизация проводится после устранения ошибок корректности:

- разделить CPU-bound и GPU-bound время;
- измерить GPU job duration, vertex/tiler/fragment/compute, queue waits и present pacing;
- проверить кэширование shader/pipeline, descriptor copies, index helpers и memory allocator;
- оценить IDVS и draw batching на реальных сценах;
- сравнить heap budget и пиковую память, включая Android system UI responsiveness;
- проверить частоты/thermal throttling без root, если доступны безопасные источники данных;
- не добавлять фиксированные задержки, искусственные caps или агрессивное batching без измерений.

**Выход:** профили до/после, подтверждённое улучшение и отсутствие роста пикового расхода памяти/нагрева/нестабильности.

### Этап 9. Длительная стабильность и регрессии

- Повторяемые короткие тесты после каждого функционального изменения.
- Длительные игровые прогоны 30–60 минут, затем несколько циклов запуска/закрытия.
- Проверка переключения foreground/background, блокировки экрана, поворота, нехватки памяти и восстановления после ошибки.
- Проверка освобождения ресурсов после завершения приложения.
- CTS smoke после каждой группы изменений; расширенный CTS regression перед кандидатом на выпуск.
- Сравнение с baseline и проверка ранее проходивших тестов.

**Выход:** нет новых критических ошибок, hangs, memory leaks или регрессий в контрольной выборке.

### Этап 10. Упаковка, документация и выпуск

- Собрать ARM64 библиотеку и WCP только после готовности кандидата.
- Проверить ZIP/WCP структуру, метаданные, пути установки, driver ID и version code.
- Проверить ELF ABI, зависимости, экспорт Vulkan entry points и отсутствие лишних библиотек.
- Рассчитать SHA-256 и сохранить manifest сборки.
- Приложить результаты CTS, PanProbe, game matrix, known issues и rollback-инструкцию.
- Выпускать пакет как experimental только с явным описанием непроверенных функций.

**Выход:** воспроизводимый релизный кандидат с доказательной документацией.

## 4. Матрица оптимизаций для G52

| Оптимизация | Текущее решение | Условие изменения статуса |
|---|---|---|
| Semaphore atom fast path / present fence changes (0075–0076) | аудит текущего поведения | CTS + stress + замер на Redmi |
| CPU descriptor copy (0077) | не считать доказанным на G52 | корректность descriptor/vertex tests и профилирование |
| IDVS | выключен по умолчанию; отдельный opt-in | отдельный G52 A/B, CTS, реальные сцены |
| IDVS overlap | не включать до IDVS baseline | после IDVS, отдельный A/B и stress |
| SSBO 16-byte vectorizer (0034/0087) | выключен | boundary tests, sentinel readback, shader replay, CTS |
| Branchless SSBO lowering (0089) | выключен | отдельные correctness и performance тесты |
| CSEL fusion / vertex-load hoisting (0089) | выключены | независимые G52 A/B, CTS и shader tests |
| JM submit batching / nonblocking Kbase (0079/0088) | выключены | отдельная синхронизационная проверка и CTS |
| Overlap tiler/fragment | source helper defaults ON unless `PANVK_OVERLAP=0`; force `PANVK_OVERLAP=0` for conservative G52 baseline | prove dependency/flicker and heap safety before enabling |

## 5. Правила экспериментов

- Менять только один фактор за прогон. Не включать IDVS, overlap, SSBO vectorizer и queue batching одновременно.
- Для каждого A/B использовать одинаковые APK/Wine/container, игру, сцену, разрешение, настройки и длительность.
- Делать не менее трёх повторов для FPS/frametime; фиксировать медиану и разброс.
- Сначала correctness, затем performance. Любой неверный pixel/readback, GPU fault, hang или рост системной нестабильности отменяет эксперимент.
- Каждый тест получает уникальное имя профиля, commit SHA, конфигурацию env и артефактные хеши.
- Сборка допустима только если она отвечает на конкретный вопрос или создаёт нужный проверочный артефакт. Никаких сборок только ради увеличения versionCode.
- Не устанавливать пакет на устройство без понятного тестового сценария и ожидаемого результата.

## 6. Протокол аппаратного теста

Для каждого теста сохранять:

- устройство/прошивку/kernel, driver version и commit SHA;
- Renderer/Graphics Driver, DXVK/Sarek/VKD3D, разрядность контейнера;
- полный `panvk_env.txt` и relevant environment;
- приложение/игру, сцену, разрешение, настройки и время прогона;
- FPS или frametime (если доступно), пиковую память, отзывчивость Android UI;
- наличие артефактов, зависаний, вылетов и момент возникновения;
- `panvk_errors.txt`, Winlator log, DXVK log, `panvk-report` и screenshots;
- baseline result и отличие от baseline.

При артефактах сначала сделать скриншот и короткий лог, затем повторить тот же сценарий на baseline. Не менять несколько настроек одновременно.

## 7. Текущий приоритет

**В работе: этапы 0–4, аудит перед новыми оптимизациями.**  
**Следующий технический фокус:** установить, возникают ли артефакты уже в простом Vulkan rendering/readback или только в D3D11/DXVK workload; параллельно проверить memory/import/present paths. До этого не активировать экспериментальные shader/queue optimizations.

Пользовательские аппаратные тесты понадобятся после подготовки отдельного диагностического пакета с одним конкретным изменением или тестовым инструментом. Текущий CI build сам по себе не считается таким пакетом.

## 8. Журнал решений

| Решение | Причина |
|---|---|
| Не использовать 72-byte atom fallback | Redmi runtime сообщает 56-byte stride и UAPI 11.46; fallback предназначен для другого ABI failure |
| Оставить 0079 queue changes opt-in | WIP, нет подтверждённого G52 CTS/stress результата |
| Оставить SSBO vectorizer и branchless lowering opt-in | G76 evidence недостаточно для G52 correctness |
| Не включать CSEL fusion и vertex-load hoisting по умолчанию | пока нет независимой G52 проверки |
| IDVS тестировать отдельно от overlap | иначе невозможно определить источник выигрыша/регрессии |
| Не считать DXVK warnings доказанной причиной артефактов | нужны минимальный тест и контрольный повтор |
| Не использовать 0.1.4 package bump как performance result | изменение версии не является runtime-оптимизацией |

## 9. История статусов

| Дата | Изменение |
|---|---|
| 2026-12-22 | Создана целевая дорожная карта Redmi 14C; зафиксированы baseline, этапы, тестовые ворота и решения по экспериментальным оптимизациям. |
| 2026-12-22 | Уточнён patch 0089: непроверенные G76 shader optimizations включаются только при буквальном `=1`; значения `=0` не активируют их. Флаги Bifrost кэшируются, чтобы не вызывать `getenv` на каждом шаге компиляции шейдера. CI-проверка новой серии ожидает результата; аппаратная проверка на Redmi 14C не выполнена. |
| 2026-12-22 | Устранена гонка при параллельной компиляции pipeline: режим branchless SSBO теперь инициализируется через `call_once`, а не через небезопасную проверку `static int`. Флаг остаётся выключенным по умолчанию для G52. |

## 10. Правило межрепозиторных изменений

Работа по PanVK ведётся в текущем репозитории. Сам факт, что PanVK используется другим проектом (например, Winlator), не является основанием автоматически менять тот проект.

Если в ходе диагностики подтверждена техническая необходимость изменения другого репозитория, действовать в следующем порядке:

1. **Подтвердить необходимость:** иметь воспроизводимый симптом, логи, минимальный тест или иной проверяемый результат, показывающий, что проблема действительно находится на стороне другого репозитория либо требует согласованного изменения на обеих сторонах. Предположения и единичный неподтверждённый симптом недостаточны.
2. **Зафиксировать задачу в документации целевого репозитория:** записать её именно там, а не только в документации PanVK. Указать доказательства, связь с PanVK, затрагиваемые компоненты и предполагаемый объём изменений.
3. **Описать ожидаемый эффект и риски:** перечислить критерии успеха, возможные регрессии, зависимости и способ отката.
4. **Согласовать отдельную работу:** запись задачи не означает автоматического разрешения менять второй репозиторий. До отдельного согласования его исходники, настройки, CI и релизные артефакты не изменять.
5. **Сохранить трассируемость:** связать записи/коммиты обоих репозиториев и документировать результаты совместной проверки.

Если необходимость не подтверждена, продолжать диагностику в текущем репозитории и не создавать задачи на изменения в соседних проектах. Не переносить ответственность между PanVK, Wine, DXVK и Winlator без изолирующих тестов.

Это правило не запрещает обоснованные межрепозиторные исправления; оно требует сначала доказать необходимость и записать план в документации того репозитория, который предполагается менять.



### 2026-12-22 — JM deferred-submit failure and atom-ID lifetime audit

Static audit of the ordered patch series (Mesa base + 0075 + 0079 + 0088)
found two unresolved correctness hazards. Neither is confirmed as a runtime
failure on Redmi 14C; both concern opt-in paths and remain disabled by default.

1. **Deferred JOB_SUBMIT error is swallowed (0079).** `kbase_defer_flush()`
   returns `void`. On ioctl failure it logs, clears each pending slot's
   `atom_number`, and drops the deferred count, but does not propagate failure
   to `kbase_kmod_job_submit_dep()` or the Vulkan queue submitter. The caller
   has already received the allocated atom ID and may have recorded it in
   `queue->last_any_atom`, `queue->last_frag_atom`, `queue->in_dep`,
   semaphore targets, and event operations. The queue submit path therefore
   cannot distinguish a submitted atom from one discarded by a failed flush.
   A flush can also happen before the final `defer_end()`: at the 64-atom
   buffer limit, while allocating another slot, or before a wait / immediate
   submit / fence export. A fix must use a sticky per-thread batch error,
   prevent further enqueue after failure, propagate failure through every
   flush-triggering API, handle zero atom returns without relying on
   `assert()`, and make the Vulkan queue return a device-lost/error result
   before publishing success signals. Merely changing `defer_end()` to return
   a boolean is insufficient because an earlier internal flush can fail.

2. **Per-queue atom ownership table can become stale (0075).** The kbase
   allocator cycles atom numbers through 1..255 and reuses a number after its
   previous slot is reclaimed. `queue->atom_seq[256]` is only updated when
   PanVK submits an atom; it has no generation/owner invalidation when kbase
   recycles that number. A later atom from another queue can therefore match a
   stale nonzero entry and be misclassified as belonging to this queue by
   `dep_type()` / newest-semaphore selection. A correct fast path needs a
   generation or ownership token shared with the allocator, or must be removed.
   Clearing the table on local completion alone is not sufficient because
   completion and reuse are observed in the kbase layer and atom numbers are
   device-context-wide.

**Disposition:** keep `PANVK_JM_SUBMIT_BATCH` and
`PANVK_JM_SEM_NEWEST` disabled by default on G52. Do not opt in for
performance testing until error propagation and atom-generation ownership
are implemented and covered by deterministic tests, multi-queue stress, and
CTS. No build, CI run, or device test was performed for this audit.


### 2026-12-22 — JM atom-slot reclamation and warm-up error audit

Further static review of the pinned Mesa base patch and ordered 0079/0088 series found additional correctness hazards. These are source-level findings, not reproduced runtime failures on Redmi 14C.

3. **Completed atom slots can be reclaimed while references remain.** `kbase_atom_alloc_try()`() allocates each submitted atom with `waiters = 1` unless `no_waiter` is requested. `kbase_wait_atom()` and `kbase_kmod_atom_release()` consume that reference; `kbase_atom_process_event_locked()` already clears a completed slot when its waiter count reaches zero. However, `kbase_reclaim_completed()` unconditionally clears every completed slot without checking `waiters`. The atom-number-only wait API has no generation token. If allocation pressure reclaims a completed slot before its waiter consumes the reference, the 8-bit atom ID can be reused; `kbase_atom_alloc_try()` then resets `atom_failed[num]` and `last_done_*[num]`. A delayed waiter for the previous atom can consequently observe the new atom with the same ID and wait for or report the wrong job. The safe invariant is that a slot with outstanding waiters must not be reclaimed/reused; alternatively the API needs generation-aware handles. Verify all no-waiter and release paths before changing reclamation policy.

4. **JM queue warm-up failures are ignored even outside deferred batching.** In `panvk_queue_submit_batch()`, the initial V/T/C and fragment paths call `kbase_kmod_job_submit_retry()`, but discard its boolean result and mark `queue->warmed_up` / `queue->frag_warmed_up` true regardless. The fragment warm-up path also ignores the result of its bounded 16 ms wait for the preceding V/T/C atom. A failed submit or failed prerequisite wait can therefore be followed by a nominally successful queue submission. This is separate from the deferred `JOB_SUBMIT` flush error and should be fixed by propagating `VkResult` from the batch helper to the queue submitter, with cleanup that always closes an active defer scope before returning. Do not paper over this with assertions.

5. **Deferred flush failure is unsafe at every flush trigger, not only `defer_end()`.** The 0079 implementation flushes before beginning a new scope, at the 64-atom capacity limit, during atom-slot allocation pressure, before waits, before immediate job submit, and before fence export. All these call sites currently discard the flush result because `kbase_defer_flush()` returns `void`. On capacity-triggered failure, `n` is reset and the next atom is still queued and returned to PanVK, even though its dependencies may refer to atoms discarded by the failed flush. Any fix must make failure sticky for the entire defer scope and reject subsequent enqueue operations; returning a status only from `defer_end()` is insufficient.

**Disposition:** no patch or runtime build was made for these findings. Keep 0079 batching and 0075 newest-semaphore ownership fast path disabled by default on G52. Before implementation, map every atom reference acquisition/release and define a generation-safe lifetime invariant, then propagate submission/wait failures through the Vulkan queue path.


### 2026-12-22 — JM waiter ownership and retry-path audit

A further call-site review of the pinned JM implementation clarified the waiter model and exposed two more error/lifetime hazards. These remain static findings; no device reproduction is claimed.

6. **Atom waiter references have only partial ownership accounting.** `kbase_atom_alloc_try()` assigns one waiter to ordinary submissions and zero to `no_waiter` submissions. `kbase_wait_atom()` consumes one waiter only after it finds a completed tracked slot; `kbase_kmod_atom_release()` also decrements one waiter and frees the slot only if completion was already observed. The queue's target-array overflow path calls `atom_release()` only for the target it evicts. The model therefore relies on every remaining target eventually being waited or explicitly released. `kbase_reclaim_completed()` currently bypasses this accounting and is the unsafe exception described above. Any fix must preserve no-waiter semantics for dependency-only atoms and account for every target replacement, sync reset/re-arm, and queue teardown path.

7. **Retry helper conflates completion failure with event-reader failure.** `kbase_kmod_job_submit_retry()` retries whenever `kbase_kmod_wait_atom()` returns false. But `wait_atom()` can return false not only for a completed errored atom, but also when `kbase_drain_events()` fails before completion is observed. In that case the original job may still be in flight and its waiter reference remains outstanding; retrying submits the same job again. The bool API loses the distinction needed to retry safely. Replace it with a result that distinguishes completed-success, completed-GPU-error, timeout, and event-reader/device error; only a known retryable GPU completion should permit another submission. Ensure the original atom reference is released or retained deliberately on every branch.

8. **Imported wait failures are discarded.** In `panvk_per_arch(gpu_queue_submit)`, the kbase sync import path calls `kbase_kmod_wait_atom(..., -1)` for excess dependencies beyond the first eight, and for all but the first imported dependency, without checking the bool result. The first dependency is stored in `queue->in_dep`, but the extra dependencies can fail and submission still proceeds. This violates the intended wait-before-submit ordering. The caller must propagate any failed wait as a queue/device error and must not publish the current submission's signal syncs as successful.

**Implementation constraints:** keep the existing conservative G52 defaults. Before touching code, design one status-bearing wait/submit contract shared by kbase job helpers and the PanVk queue layer; do not encode multiple error classes in a bool or infer them from errno after unrelated calls.


### 2026-12-22 — JM retry policy audit

9. **Warm-up retry policy retries every GPU error without classifying it.** `kbase_atom_process_event_locked()` treats every event code other than `BASE_JD_EVENT_DONE` as an error; `kbase_wait_atom()` returns only a boolean; and `kbase_kmod_job_submit_retry()` retries after every false wait result. The event ABI in this pinned source exposes `BASE_JD_EVENT_ERR_MASK`, but the helper does not inspect or classify event codes before resubmitting. Thus even a deterministic invalid-job, configuration, or memory fault is eligible for repeated submission. The exact event-code taxonomy and which, if any, failures are transient must be verified against the matching Redmi 14C kernel UAPI before designing retry policy; until then the safe default is no automatic resubmission after a completed GPU error. This is separate from the event-reader failure ambiguity documented above.

**Audit conclusion:** the current boolean wait/retry contract is insufficient for correctness. A replacement must preserve the raw completion event code, distinguish completed GPU error from event transport failure and timeout, and permit retry only for explicitly documented transient event classes. No runtime failure is claimed; this is a source-level control-flow finding.


### 2026-12-22 — JM event-code taxonomy cross-check

A public Arm `mali_base_jm_kernel.h` UAPI header was checked against the event constants embedded in the pinned JM port. This is a useful taxonomy reference, **not proof that the Redmi 14C vendor kernel exposes the identical header revision**; the exact device-side UAPI still needs confirmation.

10. **The retry decision cannot be fixed by replacing `event_code != DONE` with `event_code & 0x40`.** The reference UAPI divides events into HW non-fault values below `0x40`, HW fault values beginning at `0x40`, SW error events, SW success events, and kernel-only events. It documents non-fault statuses such as `NOT_STARTED`, `STOPPED`, `TERMINATED`, and `ACTIVE`; HW fault classes such as configuration, read/write, bus, instruction, MMU, and out-of-memory faults; SW error classes including `MEM_GROWTH_FAILED`, `TIMED_OUT`, `JOB_CANCELLED`, and `JOB_INVALID`; and a kernel-only `REMOVED_FROM_NEXT` event associated with retry after GPU reset. Therefore `0x40` alone is not a complete success/error classifier for all event classes, while treating every non-DONE code as a retryable failure is also incorrect. The event taxonomy and visibility rules must be applied before any retry policy is implemented.

11. **Current wait path discards event identity at the point where policy is needed.** `kbase_atom_process_event_locked()` stores the raw code in `last_event_code[]` and the slot's `errored` boolean, but `kbase_wait_atom()` returns only `bool`; `kbase_kmod_job_submit_retry()` then resubmits on every false. A future status result should carry at least the raw event code plus a separate transport/status category (completed, event-read failure, timeout, unknown/lost atom). The policy layer can then classify terminal GPU failures without guessing from `errno`. It must not blindly retry `JOB_INVALID`, memory faults, cancellation, timeout, or context/device termination. Retry on `REMOVED_FROM_NEXT` is not available as a normal userspace event according to the reference header, so do not depend on receiving it unless the exact Redmi vendor UAPI proves otherwise.

**Reference used for taxonomy:** Arm Mali UAPI header `mali_base_jm_kernel.h`, public copy at `https://github.com/github/securitylab/blob/c63e6adecf23cd5b23d3df72d32d7c7b41b747ff/SecurityExploits/Android/Mali/CVE_2022_46395/mali_base_jm_kernel.h` (event enum and event-code documentation). The original JM port also defines `BASE_JD_EVENT_ERR_MASK 0x40` in `patches/jm-v9/001-kbase-jm-job-atom-submission.patch` of `zenithblue-oss/panvk-kbase-android`, but that mask only identifies the HW fault range; it is not a universal event classifier.


### 2026-12-22 — JM event taxonomy verified against MediaTek r49p1 UAPI source

The previous taxonomy note is now strengthened by a matching MediaTek JM source tree rather than only a generic public Arm header. The source is the MediaTek `a16w_jm` r49p1 module tree in `osquera/android_kernel_unihertz_jellystar-mediatek_modules`, file `gpu/gpu_mali/mali_avalon/a16w_jm/drivers/gpu/arm/midgard/include/uapi/gpu/arm/midgard/jm/mali_base_jm_kernel.h` (blob SHA `c257dd336befd0355d72f38b2bcad1952ffbf060`). Its event enum matches the public Arm definitions and its adjacent kernel implementation confirms event visibility/handling. The source tree is MTK r49p1 and UAPI 11.46; a separate G52/MT6768/6.6.118-android15 investigation reports the same UAPI and identifies its module as `r49p1-03bet0`. This is a strong ABI/DDK match, but not a byte-for-byte proof of the Redmi 14C's currently loaded module revision.

12. **The non-fault numeric range contains a real fault.** In the matching r49p1 header, `BASE_JD_EVENT_TERMINATED = 0x04` is numerically inside the HW non-fault range, but the header explicitly documents it as a fault because the job was hard-stopped. Therefore neither `event_code < 0x40` nor `(event_code & 0x40) != 0` is a valid universal success test. Only `BASE_JD_EVENT_DONE == 0x01` is a completed-job success for the ordinary atom event path.

13. **Several retry-looking statuses are kernel-internal, not userspace retry instructions.** `STOPPED = 0x03` is documented as not visible to userspace; the kernel's JM completion worker puts the atom back into the scheduler. `REMOVED_FROM_NEXT` is in the kernel-only event range (0xC000) and `kbase_jm_return_atom_to_js()` likewise unpulls/requeues it internally. Userspace must not wait for or synthesize either status as a retry signal. The header's `JOB_CANCELLED` is a terminal SW error (0x4002), while `DRV_TERMINATED` is a special SW-success/info code (0x7000) indicating the KBase context/event stream has been destroyed, not successful completion of the submitted atom. In this source, event dequeue generates that code when the event list is closed and the read ioctl maps it to `-EPIPE` when no earlier events were returned.

14. **Retry policy conclusion is now stricter.** The PanVK helper's local `BASE_JD_EVENT_ERR_MASK 0x40` only catches the HW fault range. It misses `TERMINATED` (0x04), all SW error codes (0x4000 range), and context termination (0x7000). The kernel already handles its own transient stop/eviction/requeue cases internally. No userspace-visible event in this r49p1 UAPI has been established as a safe generic resubmit signal. Until a Redmi-specific exception is demonstrated, automatic userspace resubmission should be disabled for every completed non-DONE event. A failed event read, `-EPIPE`, timeout, or missing/stale atom must be returned as a distinct wait/transport/device status and must never trigger resubmission because the original job may still be in flight or the context may be gone.

**Matching implementation cross-checks:** `mali_kbase_jm.c:kbase_jm_return_atom_to_js()` requeues `STOPPED` and `REMOVED_FROM_NEXT`; `mali_kbase_jd.c:kbase_jd_done_worker()` special-cases `STOPPED` and logs other non-DONE completions as GPU faults; `mali_kbase_event.c:kbase_event_dequeue()` emits `DRV_TERMINATED` on event-stream closure; `mali_kbase_core_linux.c` maps that event to `-EPIPE` when it is the first read result. These are source-level findings, not runtime tests on the Redmi device.

**References:** [MediaTek r49p1 UAPI header](https://github.com/osquera/android_kernel_unihertz_jellystar-mediatek_modules/blob/lineage-24.0/gpu/gpu_mali/mali_avalon/a16w_jm/drivers/gpu/arm/midgard/include/uapi/gpu/arm/midgard/jm/mali_base_jm_kernel.h), [MediaTek r49p1 JM return path](https://github.com/osquera/android_kernel_unihertz_jellystar-mediatek_modules/blob/lineage-24.0/gpu/gpu_mali/mali_avalon/a16w_jm/drivers/gpu/arm/midgard/mali_kbase_jm.c), [G52/MT6768 UAPI 11.46 findings](https://github.com/0x8055/panvk-g52-oppo-a38/blob/c23d479ada9964ee9c4f55ca625d418488465103/docs/panvk-g52-oppo-a38-findings-en.md).


### 2026-12-22 — JM wait/submit call-site map and status contract

The pinned JM base patch and ordered 0075/0076/0079/0088 series were traced from the kbase atom helpers into PanVK queue, sync, event, and present paths. This closes the call-site inventory needed before any implementation. Findings remain static; no runtime reproduction is claimed.

#### Current wait semantics

- `kbase_wait_atom()` returns `true` for atom 0 or a completed `DONE` atom; it returns `false` for a completed non-DONE event, invalid/missing identity, timeout, and event-reader failure. The bool does not identify which case occurred.
- A tracked completed atom consumes one waiter reference before returning, whether success or GPU error. Timeout and event-reader failure return before consuming it. The retry helper therefore may leave the original in-flight atom's reference outstanding.
- The missing-slot fallback consults `atom_failed[]` and `last_done_atom_ctx[]`, both indexed only by the 8-bit atom ID. Allocation resets those arrays on ID reuse. There is no generation check.
- `kbase_kmod_atom_is_done()` is a separate non-consuming query. It also returns false for both "not complete" and event-drain failure; its present-fence caller treats false as a reason to try fence export, not as permission to resubmit a job.
- `kbase_kmod_job_submit_retry()` retries every false wait result. This includes event transport failure and timeout, not only a known completed GPU error. Based on the matching r49p1 event taxonomy already documented above, no userspace-visible event is currently established as a safe generic resubmit signal.

#### Wait call sites and required propagation

1. **Queue/signal sync wait callback — `panvk_jm_kbase_wait_atoms()`.** It waits each stored target through `P4_WAIT`; false becomes `VK_TIMEOUT` only when the deadline has elapsed, otherwise `VK_ERROR_DEVICE_LOST`. It does not retry. This is the closest existing status-bearing boundary, but the kbase bool still hides the underlying reason and raw event code.
2. **Imported kbase syncs in `gpu_queue_submit()`.** Up to eight imported atom targets are collected. A target beyond that array is waited immediately and its result is ignored. After collection, every target except the first is also CPU-waited with its result ignored; only the first becomes `queue->in_dep`. Any failed extra wait can therefore be followed by submission that assumes the dependency completed.
3. **Signal-target overflow in `gpu_queue_submit()`.** When the outgoing target array is full, the code waits `queue->in_dep` synchronously and ignores the result before clearing it. Failure must abort the queue operation rather than publish a successful signal.
4. **V/T/C warm-up in `panvk_queue_submit_batch()`.** A pending `queue->in_dep` is waited and cleared without checking the result. The return from `kbase_kmod_job_submit_retry()` is discarded, then `queue->warmed_up` is set true. A failed prerequisite or failed warm-up submit is therefore hidden.
5. **Fragment warm-up in `panvk_queue_submit_batch()`.** The bounded 16 ms wait for the preceding V/T/C atom is ignored. The subsequent `queue->in_dep` wait is also ignored and cleared. The fragment retry result is stored in `ok` but never used; `queue->frag_warmed_up` is set true regardless.
6. **Event status query.** The event-status path performs a zero-timeout atom wait. It sets the event signaled only on true and otherwise reports reset. This collapses "still pending" and wait/read failure into the same query result; confirm the Vulkan-facing behavior when implementing the new status contract.
7. **Trace/sync debug waits.** The `P4_WAIT` macro is also used in debug-only synchronous paths and asserted. These paths must compile against the new return type, but assertions are not a substitute for production error propagation.
8. **Present-fence readiness.** `kbase_kmod_atom_is_done()` is used before exporting a real present fence. Its false result falls back to the existing export attempt/CPU wait path; it must remain distinct from the blocking wait and must not consume the atom's waiter reference.
9. **Atom release.** `kbase_kmod_atom_release()` decrements at most one waiter for a matching numeric ID. Queue target replacement releases an evicted target, but every retained target still requires a matching wait or release. Queue teardown, sync reset/re-arm, and event replacement must be included in the final ownership ledger.

#### Deferred-submit flush triggers

The 0079 thread-local deferred list can flush at scope begin, scope end, the 64-atom capacity boundary, atom allocation pressure, before a wait, before an immediate submit, and before present-fence export. All these triggers currently call a `void` flush. On ioctl failure it clears the pending slots' atom IDs and resets the deferred count, while PanVK may already have stored those IDs in queue history, dependency fields, event operations, and signal targets. A failure at any trigger must become sticky for the entire defer scope; no later atom may be enqueued or returned as valid after that failure.

The queue helper currently returns only a `uint64_t` last-atom value. It has no channel for reporting prerequisite-wait, warm-up, or deferred-flush failure to `gpu_queue_submit()`. The queue-level repair therefore needs a status return plus explicit atom outputs, and a single cleanup path that closes an active defer scope before returning. Signal syncs must not be published as successful after a failed submit or prerequisite wait.

#### Minimum safe API/lifetime contract before coding

- Replace the boolean wait result with a typed outcome that distinguishes at least: completed successfully; completed with GPU event error (carrying the raw event code); timeout; event-reader/transport failure (carrying the transport error); context/device termination; and unknown or stale atom identity.
- Keep the raw event code separate from transport status. Do not infer the category from `errno` after unrelated calls.
- Retry policy must be conservative: no resubmission for timeout, event-reader failure, unknown/stale atom, context termination, or any completed non-DONE event unless a specific Redmi kernel event is independently proven retryable.
- Atom references must be generation-safe. Since the kernel dependency ABI itself carries only an 8-bit atom ID, a userspace generation token alone is insufficient: the allocator must also prevent numeric ID reuse while any queue, sync, event, waiter, or deferred dependency still owns a reference to that atom.
- Reclamation must never bypass outstanding waiter/reference counts. `no_waiter` dependency-only atoms, explicit release, target replacement, sync reset/re-arm, and queue teardown need a balanced ownership ledger.
- A deferred flush failure must invalidate the whole active scope, preserve enough state to release/retire every allocated atom safely, and propagate to the Vulkan queue before success signals are published.

**Disposition:** call-site inventory is complete for the pinned JM patch series. No code was changed in this pass. Keep `PANVK_JM_SUBMIT_BATCH` and `PANVK_JM_SEM_NEWEST` off by default. Next implementation work can begin only against this contract, with focused host-side tests for atom lifetime/status transitions and deterministic mocked ioctl/event-reader failures before any device build.


### 2026-12-22 — JM sync payloads do not own atom references

The ownership audit was extended through `kbase_cpu_sync` and the binary-sync lifecycle in the pinned base patch plus 0076. This exposes a separate gap from the atom-slot reclaim bug: PanVK sync payloads store atom IDs but do not acquire/release corresponding kbase atom references.

15. **Sync payload publication copies atom IDs without retaining them.** `panvk_kbase_sync_set_pending()` copies `targets[]` into a CPU sync object but does not call an atom retain/acquire API. In `gpu_queue_submit()`, the same target array is published to `queue->sync` and then copied into every signal semaphore. The kbase allocator created an ordinary atom with only one waiter reference. There is no per-sync reference increment for these multiple independent payload owners.
16. **Sync lifecycle drops/replaces atom IDs without releasing them.** The binary sync reset clears `targets[]`; signal clears `pending_data/pending_wait`; re-arm replaces targets; finish destroys the sync; and move transfers target arrays. The 0076 `kbase_sync_file_waiter_free()` additions only manage imported sync_file file descriptors, not kbase atom references. No matching `kbase_kmod_atom_release()` is performed by these sync lifecycle paths.
17. **The atom release API has only one observed PanVK caller.** In the pinned JM patch series, `kbase_kmod_atom_release()` is defined in kbase and called from the queue target-array replacement path when an older target is evicted. It is not called by sync reset, signal, set-pending replacement, move, finish, or by each independent signal semaphore payload.
18. **One atom may back multiple independent sync payloads.** The queue sync and each submitted signal semaphore can all retain the same atom IDs. The first successful CPU wait consumes the atom's single waiter reference; another sync payload may still contain the same numeric ID. Its later wait then relies on the unversioned `last_done_*` cache, which can be overwritten when that 8-bit ID is reused. Conversely, if a payload is dropped without waiting, its ownership is invisible to kbase and cannot be balanced.
19. **Current sync state transitions do not solve the ownership issue.** A successful `kbase_cpu_sync_wait_one()` changes the sync to SIGNALED and clears the callback data, but leaves the numeric target array in place. SIGNALED prevents that same payload from being re-waited through the normal path, but it does not protect another sync object holding the same atom. Reset and signal paths also do not release atom refs because the sync layer has no explicit per-target ownership token.

**Required ownership model before changing reclaim logic:** every atom reference held by a queue field, sync payload, event, imported dependency, or deferred batch must have an explicit owner and exactly one release/transfer path. Publishing a target array into a new independent sync payload must retain each referenced atom; replacing/resetting/signaling/destroying a payload must release its refs; moving a payload must transfer ownership without double-release; and target-array compaction must release only the references actually removed. The initial reference created by `kbase_atom_alloc_try()` must have a single documented first owner. Generation validation must accompany the retained reference so stale numeric IDs cannot bind to a reused slot.

**Implementation consequence:** do not simply add a waiter check to `kbase_reclaim_completed()` yet. That would expose currently unbalanced payload references and can exhaust the 255-ID pool. First add explicit retain/release semantics and test fan-out (queue sync + multiple signal semaphores), reset/re-arm, move, destroy-before-completion, multiple waiters, and queue target replacement. No code change or build was made in this audit step.


### 2026-12-22 — JM queue-cache and VkEvent atom owners

The atom ownership ledger was extended to the persistent queue fields and host-side Vulkan events. This section distinguishes an observed userspace reference from a numeric ID merely cached for later dependency submission; it does not assume that the kernel accepts stale IDs safely.

#### Additional owners and lifetime gaps

20. **Queue dependency cache.** `panvk_gpu_queue` persists `last_submitted_atom`, `last_frag_atom`, `in_dep`, `last_any_atom`, `half_frag_atom[2]`, and `last_vtc_atom`. These values are read as future `pre_dep` IDs, not just diagnostics. The queue structure has no per-field retain/release operation or generation token. Replacing a field with a newer atom also does not release the previous ID, except the separate bounded `targets[]` array has one explicit release when its last entry is replaced. Queue destruction waits on `queue->sync` for up to two seconds, then destroys the sync and frees the queue; it does not walk and release the cached dependency IDs.
21. **Queue sync and signal semaphores share one target list.** At the end of each submit, the same `targets[]` is copied into `queue->sync` and independently into every signal semaphore. The sync wait callback calls `kbase_kmod_wait_atom()` for each nonzero target. A normal submitted atom starts with `waiters = 1`, not one reference per copied sync payload. The first successful wait can consume that sole waiter and free the slot; later payload waits then fall back to the unversioned per-ID completion cache. This is not fan-out ownership.
22. **Queue sync itself does not own the queue cache.** `vkQueueWaitIdle` and queue destruction wait through `queue->sync`, which consumes target waiters. The queue's `last_*` fields remain populated and are subsequently used as dependencies. Thus a completed/waited target may still be referenced by queue fields after its tracked slot has been reclaimed. Whether a completed-ID dependency is harmless depends on exact kernel behavior when the numeric ID is no longer live or has been reused; that behavior must be verified before relying on it.
23. **Dependency-only V/T atoms are explicitly allocated with zero waiters.** In the warmed-up V/T+fragment path, `kbase_kmod_job_submit_dep(..., no_waiter=true)` is used. On event completion, `kbase_atom_process_event_locked()` immediately clears the slot because `waiters == 0`. The queue nevertheless stores that returned ID in `last_vtc_atom` and may use it in a later overlapping V/T submit as `pre_dep`. This is a particularly direct stale-ID path if the atom has completed and the numeric ID has been recycled.
24. **VkEvent stores an atom ID without a matching owner reference.** `panvk_apply_event_ops()` writes the submitted atom to `event->signal_atom`. `GetEventStatus` calls a zero-timeout `kbase_kmod_wait_atom()`; only a successful completion clears the field, and that wait consumes the atom's waiter. `SetEvent`, `ResetEvent`, and `DestroyEvent` overwrite or discard `signal_atom` without releasing its outstanding waiter. Repeated set/reset/destroy before completion can therefore strand the single waiter and retain atom slots until the unconditional reclaim path intervenes. If reclaim is repaired to respect waiters, these missing event releases become a pool-exhaustion risk.
25. **Event atom and queue atom may be the same ID.** The event's `signal_atom` is assigned from the same `last_atom` already stored in queue state and exported in sync targets. These are separate logical owners, but there is only one initial waiter. A future retain/release model must count both owners or use a shared ref-counted atom handle; merely releasing on event reset could otherwise consume the queue/sync owner's only reference.

#### Ownership ledger (current implementation)

| Holder | How it receives ID | Current lifetime behavior | Required action |
|---|---|---|---|
| Initial submitted atom | `kbase_atom_alloc_try(no_waiter=false)` | Starts with one waiter | Define initial owner explicitly |
| Dependency-only V/T atom | `no_waiter=true` | Zero waiters; slot clears on completion | Retain while any queue/dependency cache uses it |
| Queue dependency fields | Assignments after submit/import | Persist across submits; overwritten without balanced release | Retain/release on field replacement and queue teardown |
| `queue->sync` | Copies `targets[]` | Wait consumes shared single waiter | Own independent refs for every target |
| Each signal semaphore | Copies same `targets[]` | Independent payload, no additional ref | Own independent refs for every target |
| `VkEvent.signal_atom` | `panvk_apply_event_ops()` | GetStatus consumes on success; Set/Reset/Destroy drop without release | Retain on assignment, release on replacement/reset/destroy |
| Imported semaphore dependency | `panvk_kbase_sync_peek()` returns target IDs | May become `queue->in_dep`; no distinct retain visible | Transfer or retain explicitly; release after dependency no longer needed |
| Deferred batch | Stores `kbase_atom_slot *` and numeric IDs | Flush failure zeros slot IDs after IDs may have escaped to queue state | Keep failure sticky and retire escaped IDs safely |
| Event completion cache | `atom_failed[]`, `last_done_*[]` by 8-bit ID | Replaced on ID reuse; not a lifetime owner | Never use as substitute for a retained reference/generation |

#### Required verification before implementation

- Inspect the exact matching kernel JM dependency resolution path for dependencies that name an already-completed atom, a freed atom ID, and an ID reused for a different job. The userspace patch alone cannot prove these cases safe.
- Trace every queue field assignment and every sync import/peek path through replacement, reset, queue teardown, and error cleanup. A retained reference must transfer when a queue field moves into a signal payload, not be silently duplicated or dropped.
- Decide whether queue dependency fields can be reduced to a single explicitly owned tail atom plus separately owned per-heap dependencies. Do not retain all historical IDs indefinitely.
- Define semantics for `no_waiter`: it may mean "no CPU waiter" but cannot mean "no lifetime owner" while another queued job or queue cache still references the atom.
- Make event set/reset/destroy release or transfer any outstanding event-owned atom reference.
- Add deterministic tests for queue wait-idle followed by another submit, multiple signal semaphores on one submit, event reset/destroy before completion, no-waiter V/T completion followed by overlap, atom-ID wrap/reuse, and queue teardown with in-flight jobs.

**Disposition:** the ownership inventory now covers atom slots, deferred submissions, queue dependency caches, queue/signal sync payloads, imported dependencies, and Vulkan events. The current model is internally inconsistent: it mixes numeric dependency IDs, waiter counts, and copied payloads without a single ownership transfer contract. Do not patch only the reclaim condition or increment `waiters` at sync publication in isolation; first settle kernel dependency semantics and then implement one balanced reference model. No source code was changed, and no build/CI/runtime test was run.


### 2026-12-22 — MediaTek r49p1 kernel-side JM dependency resolution

Read-only cross-check against the MediaTek r49p1 source tree previously used for the UAPI audit:
`osquera/android_kernel_unihertz_jellystar-mediatek_modules`, branch `lineage-24.0`, DDK path `gpu/gpu_mali/mali_avalon/a16w_jm/drivers/gpu/arm/midgard/`. This is a strong UAPI/DDK match (UAPI 11.46 / r49p1), but it is not byte-for-byte proof of the currently loaded Redmi 14C module.

26. **The kernel dependency ABI has no generation field.** The matching UAPI defines `base_atom_id` as `__u8`, and `struct base_dependency` contains only `atom_id` and `dependency_type`. The submitted atom also carries an 8-bit `atom_number`. There is no generation, sequence token, or context cookie in `pre_dep`.
27. **Kernel resolution indexes the current context atom table by that numeric ID.** In `jd_submit_atom()`, the kernel obtains `dep_atom = &jctx->atoms[dep_atom_number]`. If that entry is UNUSED or COMPLETED with DONE, the dependency is treated as already satisfied and is not recorded. If the entry is active, the new atom is linked to that current atom's dependency list. Therefore:
    - a stale ID whose slot is still unused/completed-success is effectively ignored;
    - a stale ID whose slot has since been reused for a different active job attaches to that unrelated job.
    This confirms the ABA hazard for cached userspace IDs. It is not merely a userspace completion-cache ambiguity.
28. **ORDER and DATA differ on completed errors.** For an already completed failed atom, ORDER may be treated as satisfied for the documented event-code condition, while DATA propagates the dependency's error into the new atom. For an active atom, both types attach a dependency; completion resolution propagates failure for non-ORDER dependencies. A stale ID reused by a different active job can therefore cause either unintended serialization (ORDER) or an unrelated job failure (DATA).
29. **Kernel comments explicitly say a non-existent dependency does not block early submission.** `is_dep_valid(NULL)` returns true. The main submission path likewise treats an UNUSED/COMPLETED-DONE entry as satisfied. This is consistent with the observed behavior above and means userspace must not rely on an old ID continuing to represent the completed work after the kernel slot is reusable.
30. **Implication for the ownership fix.** The correct invariant is stronger than "do not reclaim while CPU waiters exist": do not recycle an 8-bit atom ID while any future `pre_dep` can still be submitted with that ID. Queue tail fields and `no_waiter` dependency-only atoms are therefore real lifetime owners even though they are not CPU waiters. The lifetime must extend until the last dependent submission has been accepted by the kernel, or the queue must replace/clear its cached tail before the numeric ID can be reused. Sync/event payloads additionally retain their own references until consumed or discarded.

Sources inspected:
- MediaTek `mali_base_jm_kernel.h` (UAPI blob `c257dd336befd0355d72f38b2bcad1952ffbf060`): 8-bit atom/dependency layout.
- MediaTek `mali_kbase_jd.c` (blob `8cf1df3dd04350dff63da0e86235cce8bd5addb8`): `is_dep_valid()`, `jd_submit_atom()`, `jd_resolve_dep()`, and `kbase_jd_done_nolock()`.
- MediaTek `mali_kbase_jm.c` (blob `cac12df225a0e86724ad366b521761a39e100d49`): scheduler return/requeue path for STOPPED and REMOVED_FROM_NEXT.

**Confidence boundary:** this source-level behavior is established for the inspected r49p1 tree. Before treating it as definitive for the Redmi 14C runtime, confirm the shipped module's exact DDK revision/build identity if a read-only system interface exposes it. No root, module replacement, or device modification is required or proposed. No source code was changed; no build/CI/device test was run.


#### Redmi 14C / Bifrost v7 dependency-type narrowing

The pinned PanVK queue helper `dep_type()` only consults the current-submit bitset under `#if PAN_ARCH == 9`. On Redmi 14C's Bifrost v7 path (`PAN_ARCH == 7`), it returns `BASE_JD_DEP_TYPE_ORDER` for cached queue-tail dependencies. The V/T-to-fragment edge inside the same batch is explicitly submitted as `BASE_JD_DEP_TYPE_DATA`; that immediate edge is distinct from the persistent queue-tail path.

Consequently, for the stale persistent queue-cache IDs under the current Redmi v7 build, a reused ID resolving to an unrelated active atom is expected to add an unintended ORDER wait/serialization, rather than propagate that unrelated atom's GPU error through DATA semantics. It can still damage latency, throughput, and queue progress. This narrows the likely failure mode but does not make stale IDs safe. The same kernel ABI hazard remains, and the explicit DATA edge still requires its own live-owner guarantee until the dependent fragment submission has been accepted.


### 2026-12-22 — JM wait consumption on failed events and VkEvent stale IDs

A line-level re-read of the pinned base patch `patches/base/zenithblue-jm-v7-series-on-mesa-a379b735.patch` (blob SHA `9f9523e1683adefe14c67555be7095cc83a4d6fd`) exposed a more specific failure mode in the event path.

31. **A completed GPU-error wait consumes the only waiter reference even though it returns false.** In `kbase_wait_atom()`, once the tracked slot is completed, the code computes `ok = !s->errored`, decrements `s->waiters` regardless of `ok`, clears `atom_number` when the count reaches zero, and only then returns `ok`. This is a consumption API, not a pure status query. Any caller that interprets false as “still pending” or retains the numeric ID after false can now hold an ID whose slot has already been released.
32. **JM VkEvent status polling retains a stale ID after a completed GPU error.** `GetEventStatus` polls `event->signal_atom` with a zero-timeout `kbase_kmod_wait_atom()`. It clears `signal_atom` only when the wait returns true. If the atom completed with a GPU error, the wait returns false but has already consumed the event's sole waiter and may clear the slot. The event remains RESET with the old numeric ID. After that ID is reused, a later status poll can observe the new atom's state through the same 8-bit ID and incorrectly associate it with the old event. This is a concrete ABA path in the pinned userspace code, not just a theoretical risk from queue caches.
33. **Transport failure and completed GPU error are indistinguishable to this caller.** The same boolean false is returned for a completed non-DONE event, an event-reader failure before completion is observed, timeout, invalid ID, and a missing/stale slot without a usable completion-cache entry. These cases have different ownership consequences: completed GPU error currently consumes the waiter; transport failure and timeout do not. A caller cannot safely decide whether to retain, release, retry, or latch the event state from the boolean alone.

**Required event contract:** replace the boolean result with a typed outcome and make ownership explicit. A nonblocking status query must not consume the event's owned reference. On a completed success or error, the event should latch the terminal result and release its reference exactly once; on timeout/pending or transport failure it must retain the reference and ID. Reset/destroy must release an outstanding event reference without waiting. Repeated status queries after a terminal error must return the latched error/reset state and must never consult a recycled atom number.

**Focused tests required before implementation is accepted:**
- complete an event atom successfully, poll status repeatedly, then reset/destroy;
- complete an event atom with each representative non-DONE event, poll repeatedly, force atom-ID wrap/reuse, and verify the old event never follows the new atom;
- inject event-reader failure before completion and verify the event retains its reference and does not trigger a retry;
- timeout a status poll, then complete the atom and verify exactly one terminal transition and one release;
- reset/destroy an event while its atom is pending and verify the atom remains alive only for its other owners.

**Disposition:** this is a source-level finding against the pinned patch, not a Redmi runtime reproduction. It strengthens the requirement that wait/status observation and reference release be separate operations. Do not patch only the VkEvent caller: the API contract must be corrected centrally so sync payloads, fences, queue waits, and debug waits cannot accidentally consume another owner's reference.


### 2026-12-22 — JM VkEvent ownership and binary CPU-sync payload aliasing

A second pass over the exact pinned base patch (blob SHA `9f9523e1683adefe14c67555be7095cc83a4d6fd`) refines the previous event finding and identifies a separate fan-out bug in the kbase CPU sync implementation.

34. **VkEvent owns an atom reference only by convention, but reset/set/destroy discard the ID without releasing it.** JM `panvk_apply_event_ops()` stores the submitted atom in `event->signal_atom`. `GetEventStatus()` calls the consuming `kbase_kmod_wait_atom()`; on success it marks the event signaled and clears the ID. On a completed GPU error, wait returns false after decrementing the atom slot's waiter count, while the event keeps the stale ID. Separately, `SetEvent()` and `ResetEvent()` overwrite the event state and set `signal_atom = 0` without calling `kbase_kmod_atom_release()`; `DestroyEvent()` frees the event object without releasing a still-pending signal atom. Therefore the event lifecycle has both premature reference consumption/stale-ID behavior on error and lost waiter references when reset, manually signaled, or destroyed before completion.
35. **One atom reference is copied into multiple independent binary sync payloads.** Queue submission publishes the same `targets[]` atom IDs to `queue->sync` and every signal semaphore via `panvk_kbase_sync_set_pending()`. That setter copies the numeric target array; it does not retain atom references. The `kbase_cpu_sync_move()` path transfers one payload (which is correct as a move), but there is no corresponding retain for fan-out to multiple semaphores. Each payload's `kbase_cpu_sync_wait_one()` invokes `panvk_jm_kbase_wait_atoms()`, which calls the consuming `kbase_kmod_wait_atom()` for each target. The first independent sync wait can therefore consume the only waiter reference; later sync objects still contain the same 8-bit ID and may observe a missing slot or a recycled atom. This is a concrete aliasing defect in the current fan-out design.
36. **CPU sync reset and replacement silently discard payload state.** `kbase_cpu_sync_reset()` clears `pending_data`, `pending_wait`, `targets[]`, and `target_addrs[]` without any atom release. `panvk_kbase_sync_set_pending()` replaces an existing payload after asserting only that no wait is currently in progress; it does not retire or release the old payload. The current payload may be safely replaceable only if it is already terminal and its owned references have been retired, or if ownership was transferred elsewhere. That invariant is not represented or checked.
37. **The CPU sync state machine has a concurrency window that needs separate treatment.** `kbase_cpu_sync_wait_one()` copies the callback, data, and targets under the mutex, changes state to WAITING, drops the mutex, and calls the wait callback. Reset and set_pending assert that state is not WAITING, while move also asserts neither side is WAITING. This protects the in-flight callback from payload replacement, but it does not solve ownership across copied payloads, terminal failure, or destruction. Any redesign must preserve this exclusion while making reference ownership explicit.

**Corrected ownership model required before implementation:**
- Each atom submission returns one explicit owned reference/handle. Queue history, each independently waitable semaphore payload, each event, imported dependency holder, and deferred-batch holder must either acquire their own reference or receive an explicit ownership transfer.
- A wait/status operation must be non-consuming. It returns a typed observation (pending, completed-success, completed-GPU-error, timeout, transport/context failure, invalid/stale handle). A separate release operation consumes exactly one owned reference.
- Reset, replacement, move, signal, and destroy must have explicit transfer/release semantics. A move transfers ownership; a copy/fan-out must retain; clearing a payload must release. No callback may silently consume references owned by another sync object.
- The raw 8-bit atom ID remains an internal kernel identifier. Userspace handles need a generation/lifetime token, and the slot cannot be reused while any userspace owner or kernel dependency still relies on that ID.
- `kbase_reclaim_completed()` must not bypass live ownership. Before changing it, every allocation, submit-failure, queue-target eviction, event, semaphore, queue teardown, imported dependency, and deferred-batch path must be accounted for.

**Focused tests added to the acceptance criteria:**
- one submission fans out to queue completion plus 2+ signal semaphores; wait them in every order and repeatedly;
- reset/re-arm a semaphore after pending, successful, failed, and timeout observations;
- move a pending sync and prove exactly one reference transfers;
- destroy/reset/set a VkEvent while pending; verify the atom remains alive only for other owners;
- complete an event with GPU error, poll repeatedly, force ID reuse, and prove no stale event follows the new atom;
- inject transport failure and timeout, then complete the original atom; verify no resubmit and no double release.

**Disposition:** these are static findings against the pinned patch, not Redmi runtime reproductions. Do not patch the event or sync implementation in isolation. First define the central owned-handle API and inventory every producer, copy, move, wait, reset, replacement, and destroy path.


### 2026-12-22 — kbase CPU sync imported sync_file payload lifetime

The same source-level audit of `kbase_cpu_sync` found a separate resource-lifetime defect, independent of atom ownership.

38. **Imported sync_file waiter leaks after successful CPU wait.** `kbase_cpu_sync_import_sync_file()` duplicates the incoming fd, allocates `kbase_sync_file_waiter`, and installs it as `pending_data` with `kbase_sync_file_wait_func`. On successful `kbase_cpu_sync_wait_one()`, the generic PENDING path clears `pending_data` and `pending_wait` but does not call `kbase_sync_file_waiter_free()`. The waiter allocation and duplicated fd are then unreachable by `kbase_cpu_sync_finish()`, which only frees a waiter still discoverable through `pending_wait == kbase_sync_file_wait_func`.
39. **Host signal/reset can also orphan an imported fd.** `kbase_cpu_sync_signal()` and `kbase_cpu_sync_reset()` set `pending_data = NULL` and `pending_wait = NULL` without first freeing a sync-file waiter. Once those pointers are cleared, the finish callback cannot recover the allocation or close its duplicated fd.
40. **Payload replacement currently has an inconsistent partial cleanup.** `kbase_cpu_sync_import_sync_file()` explicitly calls `kbase_sync_file_waiter_free()` before installing a new imported file, but generic `panvk_kbase_sync_set_pending()` replacement does not. This makes cleanup depend on which producer replaces the payload, rather than on one centralized ownership rule.

**Required correction:** make pending payloads tagged owned objects with one destructor/retire path. Successful wait, host signal, reset, replacement, move, and finish must each either transfer ownership or destroy the previous payload exactly once. The sync-file wait callback must not lose the waiter pointer before its fd is closed. Keep atom references and external fd/object lifetime in the same explicit payload ownership framework, but do not conflate their release operations.

**Focused tests:** import a sync_file then (a) wait successfully, (b) host-signal, (c) reset, (d) replace with another sync_file, and (e) destroy without waiting. Verify each duplicated fd is closed exactly once and the waiter allocation is freed exactly once. Include failed wait and timeout paths to verify the payload remains available when it must remain pending.

**Disposition:** static source finding only; no runtime fd-leak test or device validation has been run.

### 2026-12-23 — binary vk_sync move drops the destination payload without retirement

A follow-up check against Mesa's `vk_sync_type::move` contract found one more missing cleanup edge in the kbase CPU-sync implementation.

41. **`kbase_cpu_sync_move()` overwrites an existing destination payload without retiring it.** The function locks both sync objects, then copies `state`, `result`, `pending_data`, `pending_wait`, `targets[]`, and `target_addrs[]` from `src` into `dst`. It subsequently resets `src`. It does not inspect or destroy the previous payload in `dst` before overwriting those fields. Mesa's binary `vk_sync_type::move` contract explicitly says that if `dst` already contained an event, that event is discarded. Therefore this is not an optional optimization or a caller-only precondition: the move implementation must retire the old destination payload before replacing it. If the old destination held an imported `kbase_sync_file_waiter`, its allocation and duplicated FD become unreachable; if it held atom targets, the destination's ownership record is lost without the corresponding atom releases. This is distinct from the already-recorded source-side transfer, reset, signal, and wait-success cleanup gaps.

**Required correction:** under the established two-sync lock ordering, detach the old destination payload into a local owned object, install the source payload as a move, clear the source, then retire the detached destination payload exactly once using the same tagged-payload destructor used by reset, signal, replacement, and finish. Do not call a destructor after overwriting the destination fields, and do not release the source payload during the move.

**Focused tests:**
- move a pending imported sync_file into a destination that already owns another pending imported sync_file; verify the destination's old duplicated FD is closed once and the source FD remains live in the destination;
- move a pending atom-target payload into a destination that already owns atom references; verify only the displaced destination references are released and source references transfer unchanged;
- move from signaled/reset/failed sources into pending destinations, plus `dst == src`, and verify state, payload, and cleanup counts;
- repeat with destination payloads in terminal and pending states, ensuring no double close/release.

**Disposition:** confirmed by static comparison of the pinned kbase implementation with Mesa's binary move contract. This is not a Redmi runtime reproduction. No driver code, build, CI, or device state was changed.

### 2026-12-23 — failed imported waits publish queue dependency state before returning

A control-flow review of the kbase branch in `panvk_per_arch(gpu_queue_submit)` found a queue-state mutation that occurs before the accumulated wait result is checked.

42. **`queue->in_dep` is published even when an earlier imported-sync wait failed.** The function collects up to eight atom IDs from imported kbase sync payloads in `in_atoms[]`. It may also perform CPU fallback waits for foreign/wait-before-signal syncs. After the collection loop, it CPU-waits the extra collected atom IDs but ignores those wait results, then unconditionally assigns `queue->in_dep = n_in ? in_atoms[0] : 0`. Only after this assignment does it test `result != VK_SUCCESS` and return the error. Therefore, if a later CPU fallback wait fails after one or more atom IDs have already been collected, the queue submit returns failure while leaving `queue->in_dep` populated from the aborted submission. A later submit can consume that stale dependency as though it were a valid prerequisite. The same block also ignores failures while CPU-waiting collected atoms beyond the first, so it can publish a dependency despite a failed prerequisite wait.

**Required correction:** keep imported atom candidates and wait outcomes local until every required prerequisite has succeeded. Check every CPU wait result, including overflow and all collected atoms that cannot be represented as the single GPU pre-dependency. On any failure, return without modifying `queue->in_dep` or any other persistent queue dependency field. Only commit the selected dependency to queue state after the full wait phase succeeds. If partial atom ownership has already been acquired, unwind it according to the final generation-safe reference contract rather than storing it in the queue as a fallback.

**Focused tests:**
- collect one or more kbase atom targets, then fail a later foreign-sync CPU wait; verify the submit returns the error and `queue->in_dep` is byte-for-byte unchanged;
- fail the CPU wait for an extra collected atom; verify no first atom is published as the queue dependency;
- retry a valid submit after each injected failure and prove it does not inherit an atom from the aborted submit;
- verify all acquired references are either transferred on successful commit or retired on failure, with no double release.

**Disposition:** confirmed by static control-flow analysis of the pinned kbase JM patch. This is not a Redmi runtime reproduction. No driver code, build, CI, or device state was changed.


### 2026-12-23 — CPU sync timeout precision and WAIT_ANY polling

A focused review of the pinned kbase CPU sync wait implementation found two additional wait-path issues. Both are source-level findings; neither has been measured on the Redmi 14C.

43. **Imported sync_file waits can report timeout before the absolute deadline and can overrun it after interruptions.** The sync_file wait callback converts the remaining nanoseconds to the integer millisecond timeout accepted by poll() using floor division: (abs_timeout_ns - now) / 1000000ull. If poll() returns zero, the callback immediately returns VK_TIMEOUT without checking whether the absolute deadline has actually elapsed. For any positive remainder below the next whole millisecond, this can return early. Conversely, when poll() is interrupted with EINTR or returns EAGAIN, the loop retries with the original timeout_ms instead of recomputing the remaining time; repeated interruptions can extend the wait beyond the requested absolute deadline. This violates the absolute-timeout behavior expected by the sync wait interface in both directions.

**Required correction:** compute a fresh remaining duration on every poll iteration; round a positive duration up when converting to milliseconds, and after poll() returns zero compare the monotonic clock with the absolute deadline before returning VK_TIMEOUT. Preserve the infinite-timeout case explicitly and avoid integer overflow when converting very large remaining intervals.

**Focused tests:**
- request a deadline with a positive sub-millisecond remainder and verify the wait does not return timeout before that deadline;
- inject repeated EINTR/EAGAIN and verify total wait duration does not exceed the absolute deadline beyond documented scheduling tolerance;
- test already-expired, zero, short, and infinite deadlines;
- signal the sync_file near the deadline and verify success is not converted into an early timeout.

44. **VK_SYNC_WAIT_ANY uses an unbounded active polling loop.** The wait-many implementation handles WAIT_ANY by calling the single-sync wait with a zero timeout for every sync, then calling sched_yield() and repeating until one succeeds or the deadline expires. A zero timeout makes pending sync_file callbacks use nonblocking poll(..., 0); reset/waiting syncs also return immediately. Therefore, while no sync is signaled, the loop repeatedly scans all objects and yields without sleeping on a condition or other blocking primitive. Long or infinite WAIT_ANY waits can consume substantial CPU and scheduler bandwidth, with the work scaling with the number of sync objects. This is a deterministic property of the current control flow, although its device-level impact has not been measured.

**Required correction:** replace the tight scan/yield loop with a wait-any mechanism that sleeps until a relevant sync changes state or the deadline expires. The solution must avoid missed wakeups when a sync transitions between the scan and sleep phases, preserve timeout accuracy, and correctly handle multiple waiters and terminal failures. Do not merely add an arbitrary fixed sleep without measuring its wake latency and power/performance trade-off.

**Focused tests:**
- wait-any over several pending syncs, signal each possible index in turn, and verify prompt wakeup without a busy loop;
- race signal/reset/failure transitions against the transition from scan to sleep and verify no lost wakeup;
- test finite and infinite waits, timeout expiry, duplicate sync entries, and zero wait count according to the vk_sync caller contract;
- instrument loop iterations or CPU time to verify idle WAIT_ANY does not continuously consume a core.

**Disposition:** both findings are static analysis of the pinned base patch patches/base/zenithblue-jm-v7-series-on-mesa-a379b735.patch (blob SHA 9f9523e1683adefe14c67555be7095cc83a4d6fd). No driver code was changed; no build, CI, or device test was run.


### 2026-12-23 — queue pre-dependency is discarded when fallback CPU waits fail

A complete pass over the remaining kbase_kmod_wait_atom() call sites found an additional dependency-loss path in the first-submit warm-up and target-capacity fallbacks.

45. **Warm-up paths clear queue->in_dep and submit work even when the CPU wait reports failure.** In the first vertex/tiler/compute submission path, a nonzero queue->in_dep is passed to kbase_kmod_wait_atom(..., -1), but the boolean result is ignored; queue->in_dep is then cleared and the warm-up job is submitted anyway. The first fragment warm-up path repeats the same sequence. Because kbase_kmod_wait_atom() returns false for more than one condition, including a completed atom error and event-reader/transport failure, the caller cannot treat false as successful dependency completion. The failed prerequisite is discarded and dependent GPU work may be submitted without the required ordering. The end-of-submit fallback that CPU-waits queue->in_dep when the completion target array is full also ignores the result, clears the dependency, and continues publishing completion sync payloads. In that case a signal may be exposed even though the dependency wait did not succeed.

**Required correction:** every fallback CPU wait that substitutes for a kernel dependency must check and propagate its result. On failure, do not clear the dependency as though it completed, do not submit dependent work, and do not publish queue/semaphore completion payloads. Because the current boolean wait API conflates terminal GPU errors with event-reader failures and other invalid states, first use the typed observation/ownership contract described in the earlier JM findings; do not retry or silently drop the dependency based on false.

**Focused tests:**
- inject a completed-error result for queue->in_dep during first V/T warm-up and verify no warm-up job is submitted;
- inject event-reader/transport failure during first V/T warm-up and verify the dependency is not cleared or silently bypassed;
- repeat both cases for first fragment warm-up;
- fill the completion target array, fail the fallback wait for queue->in_dep, and verify no queue or semaphore completion payload is published;
- after each failure, verify a later valid submission cannot inherit an incorrectly cleared or stale dependency and that ownership is retired exactly once.

**Disposition:** confirmed by static control-flow analysis of the pinned kbase JM patch. This is not a Redmi runtime reproduction. No driver code was changed; no build, CI, or device test was run.


### 2026-12-23 — ordinary JM job-submit failures are not propagated to Vulkan

46. **A failed KBASE_IOCTL_JOB_SUBMIT can be treated as a successful queue submission.** The ordinary V/T and fragment paths call `kbase_kmod_job_submit_dep()`. That helper returns atom ID zero when atom allocation fails or `KBASE_IOCTL_JOB_SUBMIT` returns an error; on ioctl failure it clears the allocated slot and returns zero. `panvk_queue_submit_batch()` only checks the returned V/T and fragment atom IDs with `assert(vtc_atom)` / `assert(frag_atom)`. It has no error return channel and does not propagate the failure as a `VkResult`. With assertions disabled, execution continues: queue bookkeeping may be updated with atom zero, the failed batch can produce no completion target, and `panvk_per_arch(gpu_queue_submit)` can still publish queue and semaphore sync payloads and return `VK_SUCCESS`. With assertions enabled, the application instead hits an assertion rather than receiving a recoverable Vulkan submission error. This is separate from the already-recorded warm-up path, which ignores the boolean result of `kbase_kmod_job_submit_retry()`.

**Required correction:** make batch submission return a typed result that distinguishes V/T submit failure, fragment submit failure, and successful atom submission. Propagate allocation/ioctl errors through `panvk_per_arch(gpu_queue_submit)`; do not mark the batch/queue as submitted, clear dependencies, publish completion payloads, or return `VK_SUCCESS` after a failed job submit. If V/T was submitted but fragment submission fails, retain and correctly retire the V/T atom while reporting the failed overall submit; define how already-enqueued work is represented to queue completion and teardown.

**Focused tests:**
- inject atom-table allocation failure for V/T and fragment jobs and verify `vkQueueSubmit` does not return success or publish a completion signal;
- inject `KBASE_IOCTL_JOB_SUBMIT` failure separately for V/T and fragment jobs;
- test V/T success followed by fragment failure and verify the submitted V/T atom remains owned until safely retired;
- run with assertions enabled and disabled and verify both configurations return consistent Vulkan errors rather than aborting or silently succeeding;
- verify queue dependency state, `last_*_atom` fields, batch `issued` state, and sync payloads remain consistent after each failure.

**Disposition:** confirmed by static control-flow analysis of the pinned JM patch's `kbase_kmod_job_submit_dep()` and `panvk_queue_submit_batch()` paths. This is not a Redmi runtime reproduction. No driver code was changed; no build, CI, or device test was run.


### 2026-12-23 — queue retains a consumed last-submitted atom ID for future empty submits

47. **`queue->last_submitted_atom` outlives the atom waiter reference and is reused by later submits.** The queue structure documents this field as the last submitted atom and the JM submit path updates it when a batch returns a nonzero atom. There is no corresponding clear/release of this field in the pinned JM queue path. At the end of every submit, when the current submit produced no completion targets, the code copies `queue->last_submitted_atom` into the new `targets[]` array so an empty submit still waits for earlier queue work. However, the atom reference is consuming: `kbase_kmod_wait_atom()` decrements `s->waiters` when it observes completion, and the CPU sync wait callback uses that function. A prior wait on `queue->sync` or on a semaphore carrying the same copied target can therefore consume the only waiter while `queue->last_submitted_atom` continues to hold the numeric ID. A later empty submit republishes that stale ID. If the slot has been reclaimed and the 8-bit atom ID reused, the later wait can observe or wait for an unrelated atom; even without reuse, it relies on historical completion-cache state rather than a live owned atom reference. This is a persistent queue-field aliasing problem in addition to the already-recorded sync fan-out ownership issue.

**Required correction:** do not retain a bare atom number in `queue->last_submitted_atom` after its ownership has been transferred to completion syncs. Represent queue completion with an independently owned reference, or keep a queue-owned reference and explicitly retain/release it when updating the field. When an empty submit needs to cover prior work, transfer/retain a valid live reference before publishing it; clear the field only after its ownership is retired. The fix must also account for the queue sync and semaphore fan-out so one waiter cannot consume another owner's reference.

**Focused tests:**
- submit GPU work, wait the queue completion sync, then submit an empty batch and verify it does not reference the consumed atom ID;
- submit GPU work, signal a semaphore with the same targets, wait the semaphore first, then submit an empty queue operation;
- force atom-ID reuse after the prior completion and verify the empty submit cannot wait on an unrelated new atom;
- verify queue destruction and repeated empty submits release the queue-owned reference exactly once.

**Disposition:** confirmed by static control-flow analysis: the pinned JM patch assigns `queue->last_submitted_atom`, reads it in the empty-target fallback, and contains no clear/release site for the field. The consuming behavior is implemented by `kbase_wait_atom()` and the JM CPU sync callback. This is not a Redmi runtime reproduction. No driver code was changed; no build, CI, or device test was run.


## 12. Сводный журнал работ, решений и незавершённых задач

Этот раздел фиксирует фактический объём работы, изменения аудиторской ветки, проверенные гипотезы, ограничения проведённых проверок и дальнейшие действия. Он дополняет детальные findings выше и не заменяет их.

### 12.1. Контекст и неизменяемые ограничения проекта

- Цель — отдельный пользовательский PanVK для Redmi 14C / Mali-G52 MC2 в Winlator через WCP/AdrenoTools. Это не порт системного Android-драйвера.
- Не менять системный Mali driver, /vendor, ядро, прошивку или Android userspace вне пакета Winlator.
- Не требовать root или разблокировки загрузчика.
- Работать в этом репозитории и на отдельной ветке аудита. Не менять Winlator, Proton или другие репозитории автоматически.
- Не переносить результаты с Mali-G76/G72 на Mali-G52 без отдельной проверки.
- Стабильность и производительность равноправны. Корректность, отсутствие зависаний и предсказуемая память важнее непроверенного ускорения.
- Не выпускать и не устанавливать промежуточные APK/WCP. Не запускать полную сборку или CI «на всякий случай».
- Статический анализ, успешное применение patch, компиляция, CI и тест на Redmi — разные уровни доказательств. Один не подменяет другой.

### 12.2. Что было сделано в репозитории

**Аудиторская ветка:** redmi14c-jm-safety-audit.

Ветка используется для изолированной проверки JM/kbase и документации. Основная рабочая ветка redmi14c-dev не является целью этих коммитов.

**Patch 0089 — G52 shader safety gate**
- G76-настроенные CSEL fusion, vertex storage-load hoisting и branchless robust SSBO lowering переведены в opt-in для целевого G52 профиля.
- Включение допускается только при буквальном значении переменной окружения =1; unset и другие значения не включают эксперимент.
- Сохранены явные force-off переключатели.
- Исправлен контекст SSBO hunk относительно предшествующего patch 0034.
- Восстановлен opt-in путь vertex load hoisting.
- Lazy environment caches переведены на атомарную инициализацию, чтобы исключить гонку при первом чтении из нескольких потоков.
- После правок проверены фактические hunk counts и diff sections. В процессе аудита исправлена ошибка, при которой continuation lines ошибочно превращались в additions.
- Последний известный коммит, затрагивавший patch 0089: cd93bb136e2b7426f662eae0bd3fbb8eeaefa94a.

**Patch 0088 — JM/kbase WIP opt-in**
- Непроверенные изменения из patch 0079 (nonblocking event reader, deferred submit batching, newest-only semaphore behavior и event batching) оставлены выключенными по умолчанию.
- Для каждого экспериментального режима оставлено отдельное явное включение через =1.
- Исправлены атомарные чтение/инициализация runtime flags и кэшей, включая PANVK_JM_SUBMIT_BATCH, PANVK_KBASE_EVENT_BATCH, newest-only state, event batch state и push-constant reuse state.
- Исправлены diff headers и offsets; повторно проверены все пять hunk counts и четыре diff sections.
- Patch не объявлен проверенным на Redmi и не включён в рабочую ветку.
- В истории аудита присутствуют промежуточные коммиты caa2a8b, b2dc67b, bd2b8c1, bfe2c0c и 073f572. При оценке текущего состояния нужно смотреть итоговый файл patch на HEAD ветки, а не считать каждый промежуточный коммит самостоятельным релизом.

**Статический JM/kbase audit**
- Прослеживались submit, atom allocation/reclaim, wait/retry, warm-up, queue dependencies, VkEvent, CPU sync, sync_file import/export, move/reset/signal/finish, wait-one/wait-many и публикация completion payloads.
- В документацию внесены findings 1–48 с описанием наблюдаемого control flow, последствий, требуемой модели исправления и focused tests.
- Findings 1–47 являются результатами анализа исходного кода и pinned patch series. Это не 47 воспроизведений на устройстве.
- Особое внимание уделено ownership 8-bit atom IDs: consuming wait API, fan-out одного atom ID в несколько sync objects, потеря payload при reset/replacement/move, stale IDs в VkEvent и queue fields, а также отсутствию единого typed result для ожидания и submit.
- Выявлены отдельные пути, где ошибки submit/wait могут быть проигнорированы и затем наружу публикуется успешный queue submission или completion signal.
- Проверены временные ограничения sync_file wait и поведение WAIT_ANY, включая активный polling loop.

### 12.3. Главные группы подтверждённых статических проблем

Подробные доказательства и тестовые сценарии находятся в индивидуальных записях findings 1–47 выше.

| Область | Установленная проблема |
|---|---|
| Atom lifecycle | Reclaim не учитывает все живые waiter references; возможен преждевременный reuse ID. |
| Wait API | Boolean result смешивает GPU completion error, timeout, invalid/stale atom и event-reader/transport failure. |
| Retry | Retry может повторно отправить работу после ошибки event transport, когда исходный submit мог уже находиться в полёте. |
| Warm-up | Ошибки submit/wait игнорируются, а очередь может помечаться warmed-up или продолжать работу. |
| Deferred batching | Flush возвращает void; ошибка flush теряется на разных call sites, а atom IDs могут публиковаться без успешно отправленного job. |
| Queue dependencies | Ошибки ожидания импортированных и fallback dependencies игнорируются; возможна публикация состояния после неуспешного ожидания. |
| Job submit | Ошибки allocation/ioctl могут превратиться в atom ID 0, assertion либо внешне успешный Vulkan submit. |
| Atom ownership | Одна consuming waiter reference раздаётся нескольким независимым sync objects без retain. |
| VkEvent | Set/reset/destroy и error path не согласованы с ownership signal atom; stale ID может пережить потребление ссылки. |
| CPU sync payload | Reset/replacement/move могут терять прежний payload без единого destructor/retire path. |
| sync_file | Успешное ожидание и некоторые очистки теряют объект waiter и дублированный FD. |
| sync_file timeout | Миллисекундное округление вниз может дать ранний timeout; EINTR/EAGAIN могут продлить ожидание за абсолютный deadline. |
| WAIT_ANY | Цикл scan + sched_yield без блокирующего ожидания может постоянно потреблять CPU. |
| Queue last atom | last_submitted_atom хранит числовой ID после того, как единственная consuming reference могла быть погашена. |

### 12.4. Что исследовалось, но не стало подтверждённым finding

Эти направления нельзя считать доказанными дефектами и нельзя исправлять на основании одного предположения:

- Возможное конкурентное окно при замене imported sync_file waiter в kbase_cpu_sync_import_sync_file(). Необходимо сначала доказать, что соответствующий concurrent host access разрешён Vulkan external synchronization contract и реально достижим в caller paths.
- Возможный use-after-free между kbase_cpu_sync_finish() и конкурентным wait. Lifetime contract может запрещать такой вызов.
- Возможная гонка signal/reset и WAITING state. Нужна проверка всех API contracts и call sites.
- Возможная ошибка WAIT_ANY при ошибке первого sync, когда другой sync уже signaled. Требуется подтвердить семантику Mesa vk_sync caller contract.
- Возможная обработка POLLNVAL как успеха. Требуется доказать, что invalid FD достижим при корректном владении и допустимом API usage.
- Поля last_frag_atom, last_any_atom, half_frag_atom и другие queue dependency IDs сохраняют числовые atom IDs. Их полный write/read/clear inventory начат, но влияние на G52 arch7 не доказано. Нельзя объявлять их ошибочными только потому, что очевидный userspace release отсутствует: нужно подтвердить kernel dependency semantics и reuse behavior на целевом vendor kbase.
- Изучен связанный публичный Bifrost kernel source, в котором kernel разрешает dependency ID через atom table и связывает зависимость с активным atom. Это только сравнительный материал, не исходник точной vendor-версии Redmi 14C. Он не подтверждает поведение целевого ядра.
- Зелёные артефакты и высокое потребление памяти из прежнего игрового теста не локализованы окончательно. Они не доказывают сами по себе дефект PanVK, DXVK, Wine или Winlator.

### 12.5. Что планировалось сделать, но пока не выполнено

1. Закончить inventory всех persistent queue atom fields: каждое поле, все места записи/чтения/очистки, срок жизни соответствующей atom reference и все пути ID reuse.
2. Найти точный или максимально близкий исходник vendor kbase r49 для ядра Redmi 14C и проверить семантику pre_dep, atom reuse, completion event и ошибки. Если точный исходник недоступен, явно сохранить этот пробел в доказательствах.
3. Завершить полную карту producer/consumer для CPU sync payloads, VkEvent и sync_file: create/import, copy/fan-out, move, wait, signal, reset, replace, export, finish/destroy.
4. Проверить Vulkan external synchronization rules для каждого подозреваемого concurrent path и проследить реальные callers. Не вводить гипотетические race findings без доказательства легального конкурентного доступа.
5. Сформировать единую безопасную модель исправления до редактирования runtime-кода:
   - typed atom handle/result вместо неоднозначного bool и голого ID;
   - отдельные retain/release операции;
   - ownership reference на каждого независимого потребителя при fan-out;
   - move как transfer ownership с корректным retire старого destination payload;
   - tagged payload destructor для atom targets и sync_file waiter;
   - единый cleanup для reset, replacement, signal, finish и destroy;
   - запрет публикации completion payloads и queue state после failed submit/wait;
   - retry только для явно классифицированного безопасного результата;
   - ID не переиспользуется, пока на него ссылается любой живой owner или kernel dependency.
6. Разбить исправления на небольшие логически независимые patch series с тестами на host, затем на устройстве. Не начинать массовый rewrite до завершения ownership map.
7. Подготовить focused tests для каждого finding: fault injection allocation/ioctl/event read, atom ID reuse, fan-out waits, sync_file FD close counts, move/reset/replacement, timeout/EINTR, WAIT_ANY wakeup, failed imported dependency и partial V/T success + fragment failure.
8. После статических исправлений выполнить patch-application checks и точечные host tests. Полную Android/WCP сборку делать только когда появится конкретный интеграционный кандидат и будет понятно, какой вопрос она проверяет.
9. После готовности кандидата провести PanProbe/CTS и контролируемые тесты на самом Redmi 14C. Только затем возвращаться к DXVK compatibility ladder и игровым A/B.
10. Отдельно разобрать Android UI slowdown и memory pressure с измерениями, не вводить произвольные heap caps или таймауты.

### 12.6. CI, сборки и действия, которые намеренно не выполнялись

- Workflow run #87, ID 51089276314, подтверждён как cancelled. Job сборки ARM64 PanVK/WCP оставался в работе; получить его логи не удалось (запрос логов вернул 404).
- Workflow run #88, ID 51093416325, также подтверждён как cancelled. Он был запущен изменением в основной ветке до того, как это было замечено; после просьбы остановить дальнейшую сборку она не использовалась как доказательство.
- Инструмент отмены workflow в доступном GitHub наборе действий отсутствовал. Поэтому нельзя утверждать, что отмена была выполнена через этот интерфейс; статус cancelled проверен чтением GitHub run state.
- В build preparation обнаружен тихий участок: prepare-tree.sh выполнял quiet clone/fetch полного репозитория зависимости, а scripts/build-android-deps.sh перенаправлял вывод Meson/Ninja libdrm в лог-файл и показывал его при ошибке. Это правдоподобно объясняет отсутствие видимых логов, но не доказывает, что именно на этом шаге завис run #87.
- После отмены #87/#88 новые CI runs не запускались.
- В рамках текущего JM safety audit не выполнялись полная сборка PanVK, упаковка WCP, установка на телефон, runtime тесты, CTS или игровые прогоны.
- Не менялись системный драйвер, Android, /vendor, ядро, прошивка и другие репозитории.
- Статические изменения patch 0088/0089 не следует считать runtime-проверенными или готовыми к включению по умолчанию.

### 12.7. Состояние веток и контроль целостности до добавления этого журнала

- Audit branch HEAD: 3154c8d0e233d7266ccdd7e0f3b14ea5664d4ac0.
- Рабочая ветка redmi14c-dev HEAD: 3a382f58f32819f350280a6f9c05fab7e0c688c1.
- SHA файла до добавления этого раздела: 5411a8a5ef2826313ebabbe170b34f376ec1bf95.
- Все предыдущие записи findings и patch audit находятся в этом же документе.
- При дальнейшем обновлении сначала читать актуальный файл и SHA; после commit перепроверять audit branch HEAD, blob SHA файла и неизменность redmi14c-dev.

### 12.8. Ближайшая последовательность продолжения

1. Продолжить queue atom field inventory и доказать либо снять подозрения по last_frag_atom, last_any_atom, half_frag_atom и related fields.
2. Закончить ownership matrix для всех atom и CPU sync payload paths.
3. Сверить external synchronization contract и target kernel semantics.
4. Описать целевую ownership/state machine и минимальный набор regression tests.
5. Только после этого начинать исправление runtime-кода в отдельной серии коммитов на audit/dev branch, не меняя main и не запуская CI без конкретной необходимости.

**Итоговый статус на дату записи:** аудит JM/kbase выявил существенные риски управления atom/sync ownership и обработки ошибок; patch 0088/0089 получили защитные изменения и статическую проверку структуры. Архитектура безопасного исправления ещё не реализована, findings не закрыты, целевой Redmi runtime/CTS не проверен. Проект не готов к заявлению о стабильном PanVK release.


### 12.9. 2026-12-23 — inventory persistent queue atom fields (static source audit)

The next audit step was performed against the exact pinned base patch in `patches/base/zenithblue-jm-v7-series-on-mesa-a379b735.patch` (the patch is the source of the JM queue implementation being audited). This is a field inventory, not yet a claim that every stored dependency ID is invalid: the exact Redmi vendor kbase r49 dependency-resolution semantics remain unverified.

| Queue field | Writes | Reads / use | Current ownership observation |
|---|---|---|---|
| `last_submitted_atom` | Updated from each nonzero batch return atom | Used for event-op fallback and when an empty submit has no new targets | No clear/release site found. Finding 47 already documents the consumed-ID reuse path. |
| `last_any_atom` | Updated after V/T/C and fragment submissions | Used as the next V/T/C or fragment pre-dependency | No clear/release site found. It aliases the latest `last_vtc_atom` or `last_frag_atom`; it is not an independent reference. |
| `last_frag_atom` | Updated on fragment submission | Used as a fallback dependency and as the prior-fragment dependency when overlap is enabled | No clear/release site found. It aliases the same fragment ID also stored in `last_any_atom` and `half_frag_atom[heap_half]`. |
| `half_frag_atom[2]` | Updated for the selected tiler-heap half after fragment submission | Read by the overlap V/T path for that heap half | No clear/release site found. Values persist across submits and heap-half reuse. Correction from section 12.16: the pinned `panvk_overlap_enabled()` helper defaults to ON unless `PANVK_OVERLAP=0`; therefore overlap is not source-default-disabled on G52. Do not treat it as opt-in without verifying the runtime environment. |
| `last_vtc_atom` | Updated after V/T/C submission | Read by the overlap V/T path as its second dependency | No clear/release site found. When a V/T atom is submitted with a following fragment job, the submit helper passes `no_waiter=true`; its userspace slot may therefore be reclaimed as soon as completion is observed. |
| `in_dep` | Set from the first imported GPU-wait target | Passed as a job dependency, or synchronously waited when the path cannot preserve it; then cleared | This is borrowed from an imported sync payload rather than created by the queue. The exact point at which the source payload's ownership is consumed/retained still needs to be traced through the sync import and queue caller contract. |

Additional verified details:

- `submit_atoms` is zeroed at the start of each `vkQueueSubmit`, then populated by `note_submitted()`; it only exists under `PAN_ARCH == 9`. It is not the lifetime tracker for the Redmi Mali-G52 / PanVK v7 path.
- `last_vtc_atom` and `last_any_atom` are written from the same V/T/C atom. If a fragment job follows, the V/T/C atom is submitted with `no_waiter=true`; the fragment atom becomes the batch's returned completion target.
- A fragment atom is returned as the batch completion atom and is also copied into `last_frag_atom`, `last_any_atom`, and one `half_frag_atom[]` slot. Those are multiple numeric aliases, not multiple retained waiter references.
- The userspace atom allocator cycles through 8-bit IDs 1..255. `kbase_reclaim_completed()` clears every completed slot without checking `waiters`; therefore a persistent queue field cannot be assumed safe merely because the corresponding slot was initially allocated with a waiter.
- `dep_type()` marks dependencies as DATA only when the atom is in the current-submit bitset on arch 9; otherwise it uses ORDER. This changes error propagation semantics, not atom ownership or generation safety.
- The pinned userspace patch writes dependency IDs into `base_jd_atom.pre_dep[]`, but the exact target-kernel behavior when a dependency has already completed or its 8-bit ID has been reused is still not established for the Redmi vendor kernel.

**Current disposition:** the source inventory confirms that queue state contains several long-lived numeric aliases, including no-waiter V/T atoms on the V/T+fragment path. It does not yet prove the kernel will mis-resolve every such dependency: kernel-side dependency lookup and the exact vendor r49 implementation must be checked before prescribing a runtime fix. Do not clear these fields opportunistically; that could break queue ordering or tiler-heap safety.

**Next actions:**
1. Trace the full source and caller contract for `panvk_kbase_sync_gpu_wait_targets()`, `panvk_kbase_sync_set_pending()`, `kbase_cpu_sync_wait_one()`, and imported sync payload lifetime to settle `in_dep` ownership.
2. Locate the closest public kbase r49 source and compare atom lookup, pre_dep resolution, atom reuse, completion event ordering, and dependency references with the Redmi kernel's reported UAPI 11.46. Record any source-version mismatch explicitly.
3. Complete the read/write/retire map for all persistent queue fields, including queue destroy and queue idle paths, then define the ownership state machine before editing runtime code.
4. Add focused host tests for queue-field aliasing, ID reuse, empty submits, overlap heap-half reuse, and imported dependency ownership. Do not run full Android/WCP builds or CI until a specific integration candidate exists.

**Verification boundary:** static source inspection only. No driver code was changed; no build, CI, WCP packaging, install, Redmi runtime test, CTS, or game test was performed by this inventory.


### 12.10. 2026-12-23 — imported sync payload and `in_dep` ownership trace

The next part of the planned ownership map was traced through the pinned base patch:

1. `panvk_kbase_sync_gpu_wait_targets()` locks the source sync, copies its numeric `targets[]` into the caller's output, and unlocks. It does not retain an atom reference or transfer the source payload.
2. `panvk_per_arch(gpu_queue_submit)` copies those IDs into a local `in_atoms[]`; the first becomes `queue->in_dep`, while additional IDs are passed to consuming `kbase_kmod_wait_atom()` calls. Those extra wait results are ignored in the pinned implementation (already covered by findings 8 and 45).
3. `queue->in_dep` is later supplied as a kbase `pre_dep`, or synchronously waited and cleared on fallback paths. The queue field itself has no retain/release operation.
4. `panvk_kbase_sync_set_pending()` copies the same target IDs into each binary sync payload. It does not increment atom waiter ownership. Queue sync and each signal semaphore therefore remain independent sync objects containing aliases to the same numeric atom targets (finding 35).
5. `kbase_cpu_sync_wait_one()` copies the payload under the sync mutex, invokes its wait callback outside the mutex, and the JM callback calls consuming `kbase_kmod_wait_atom()`. A successful or completed-error atom wait can consume the waiter reference represented by that ID.
6. `kbase_cpu_sync_move()` transfers the payload fields from source to destination and clears the source; this is an ownership transfer at the sync-payload level. It does not create an additional atom reference.
7. `kbase_cpu_sync_reset()` clears payload pointers and target IDs without atom retirement. `kbase_cpu_sync_signal()` similarly drops pending payload state. `kbase_cpu_sync_finish()` only frees the sync-file waiter object; it has no atom-target cleanup. These paths overlap with finding 36 and the sync-file cleanup findings.

**Disposition:** the static trace confirms that imported GPU-wait targets are borrowed numeric IDs, then stored in `queue->in_dep` without a separate userspace atom retain. It also confirms that sync payload copies do not create independent atom waiter references. This strengthens the ownership/fan-out findings 8, 21, 35, 36 and 45; it is recorded here as additional evidence rather than counted as a duplicate new finding. The exact kernel-side lifetime of a dependency after successful `KBASE_IOCTL_JOB_SUBMIT` remains unresolved for the Redmi vendor kernel.

### 12.11. CI correction — unrelated dev-branch retry

During the preceding conversation, a retry was mistakenly triggered for workflow run #88 on `redmi14c-dev` while the active audit branch was `redmi14c-jm-safety-audit`. This was not an audit-branch build and must not be treated as evidence for the audit branch.

- Run ID: `51093416325`, attempt 2; job ID: `158426870018`.
- Dependency installation and NDK r30 resolution succeeded.
- The build stopped during patch application: patch `0087 panvk/v7: make SSBO load vectorization opt-in on target` did not apply at `src/panfrost/vulkan/panvk_vX_shader.c:724`.
- PanVK compilation, DXVK probe, package creation, and artifact upload were skipped. No WCP or APK artifact was produced by this run.
- No changes were made to `redmi14c-dev` by this documentation update. The audit branch remains the only branch changed here.

**Follow-up:** investigate patch 0087's context against the pinned Mesa + base series on the correct branch only if/when build validation becomes necessary. Do not rerun CI merely to retry the same uncorrected patch application failure.


### 12.12. 2026-12-23 — public Bifrost JM kernel comparison for atom-ID lifetime

A public Arm Bifrost r44p0 kernel source was located and inspected as the closest usable public JM implementation found in this pass. This is a comparative source, not the Redmi 14C vendor kernel and not proof of the exact r49 implementation. The target device still reports kernel 6.6.118-android15 and kbase UAPI 11.46; no exact matching vendor source was found.

Source files inspected:

- bifrost/r44p0/kernel/drivers/gpu/arm/midgard/mali_kbase_jd.c (public blob a67674622ac5408665f19a0677da3b41c33f23e0).
- bifrost/r44p0/kernel/drivers/gpu/arm/midgard/mali_kbase_event.c (public blob 910c51170ae8e92002746117f851b62a44d12bb4).
- bifrost/r44p0/kernel/drivers/gpu/arm/midgard/jm/mali_kbase_jm_defs.h (public blob c3672b1b9baed660b870741022a9976d460c6a89).

Verified behavior in this public r44p0 implementation:

1. base_atom_id is an 8-bit identifier and the kernel maintains BASE_JD_ATOM_COUNT atom slots. kbase_jd_submit() selects the new atom slot by user_atom.atom_number and waits until that slot reaches KBASE_JD_ATOM_STATE_UNUSED before reusing the same number (JD source around lines 1166–1214).
2. A submitted pre_dep is resolved by indexing jctx->atoms[dep_atom_number]. If the selected slot is UNUSED or COMPLETED, the code treats it as an already-finished dependency when its stored event code is BASE_JD_EVENT_DONE; otherwise it propagates the stored failure according to dependency type. If the slot is still active, the kernel stores a pointer to that atom and links the dependent atom into its dependency list (JD source around lines 825–868).
3. The event path changes the atom slot to UNUSED in kbase_event_process(), then wakes waiters. For normal events this occurs during kbase_event_dequeue(); event-suppressed atoms use the no-report processing path. Thus slot reuse is gated by kernel event processing, not by a generation-bearing handle. The 8-bit ID alone does not distinguish an old completed atom from a later occupant of the same slot (event source around lines 32–53 and 87–97).
4. Once a dependency has been resolved while the target atom is still active, the kernel pointer/list relationship tracks that active atom. The risky interval is specifically a userspace-held numeric ID that outlives the corresponding event/slot lifetime and is submitted again after the slot has become reusable. If the slot is still unused with a successful stored event, the dependency is treated as complete; if the same ID has since been reused for a new active atom, the lookup can bind to that new occupant. This is a concrete hazard model in r44p0, not yet a proven Redmi r49 defect.
5. The public r44p0 code therefore supports the need to distinguish atom-ID aliases from retained kernel dependencies. It does not justify adding a guessed userspace reference counter: the kernel's actual lifetime is tied to JD slot state and event processing, and the target vendor implementation must be checked before changing PanVK ownership.

Version and applicability boundary:

- This is Bifrost r44p0 JM source, not r49p0 and not the Redmi vendor source. It is closer to the target architecture/path than the previously consulted r9p0 source, but release-version equivalence is not established.
- The Redmi UAPI report (11.46), Android kernel version (6.6.118), and JM atom stride (56 bytes) do not by themselves prove the vendor tree is byte-for-byte or behaviorally identical to this r44p0 source.
- No exact r49p0 public JM source was located in this search pass. Do not silently label r44p0 as r49p0.
- No runtime change is authorized by this comparison. Persistent queue fields must not be opportunistically cleared, and no new retain/release scheme should be implemented until the target kernel contract and all PanVK caller paths are reconciled.

Updated audit direction:

1. Compare the r44p0 behavior above with any exact vendor-kernel evidence that can be obtained from the device's exposed build metadata or a matching public source tree; preserve the source-version mismatch if none exists.
2. Finish the PanVK-side queue idle/destroy and event-consumption map, especially whether each persistent queue ID can be observed after the corresponding kbase_kmod_wait_atom() consumed its event.
3. Build a state table that distinguishes (a) a live kernel dependency pointer, (b) a completed atom whose event is not yet consumed, (c) a consumed/reusable atom slot, and (d) a stale numeric alias copied into queue/sync state.
4. Only then specify the smallest ownership-safe PanVK correction and focused host tests. No Android/WCP build, CI run, package, install, or device test was performed for this comparison.


### 12.13. 2026-12-23 — PanVK host atom-slot lifetime and fan-out cross-check

The pinned JM implementation in the base patch was re-read around atom allocation, event ingestion, wait/release, and queue sync publication. This is a source-level cross-check of findings already tracked in the audit; it is not a new runtime fix.

Observed host-side state transitions:

1. kbase_atom_alloc_try() allocates a unique numeric atom ID from 1..255 and a host slot. A normal submit starts with waiters=1; a no_waiter submit starts with waiters=0. kbase_kmod_job_submit_dep() writes dep0/dep1 into the kernel pre_dep fields as 8-bit atom IDs and does not retain either dependency in the host atom table.
2. kbase_atom_process_event_locked() marks the matching host slot completed and stores its error state. If waiters is already zero, it clears atom_number immediately. Otherwise the slot remains present until a waiter is consumed or another path reclaims it.
3. kbase_wait_atom() consumes at most one waiter when it finds a completed slot; when that decrement reaches zero it clears atom_number. If the slot is absent, it falls back to per-ID last_done/atom_failed metadata. That fallback is not a generation-bearing handle and is reset when the same numeric ID is allocated again.
4. kbase_kmod_atom_release() decrements one waiter and clears a completed slot when the count reaches zero. It does not create or validate a distinct owner identity; callers must already know they own one waiter.
5. kbase_reclaim_completed() clears atom_number for every completed slot without checking waiters. Therefore waiters is not a hard lifetime guarantee under atom-table pressure. A later wait can be forced onto the per-ID fallback or can observe a subsequently allocated occupant after ID reuse.
6. The queue completion sync and each signal semaphore receive copies of the same target IDs through panvk_kbase_sync_set_pending(). Those copies do not increment waiters. The host implementation consequently has one waiter count associated with the submitted atom, not one independently retained waiter for every published sync payload.

Implications for the ownership model:

- The atom slot's single waiter is a consumable completion-observation token, not a general-purpose reference count for arbitrary copies of the numeric ID.
- A copied target ID may outlive the one waiter or the host slot. Per-ID completion metadata can answer a wait only until that numeric ID is reused; it cannot distinguish generations.
- Force-reclaiming completed slots despite waiters makes the lifetime boundary weaker under table pressure than the simple waiter count suggests.
- This confirms and sharpens the existing fan-out/ID-reuse findings (including findings 8, 21, 35, 36, 45 and 47); it is recorded as supporting evidence, not counted as another duplicate finding.
- Do not patch by merely incrementing waiters at each copy site: there is no generation token in the kernel ABI, and every copy, move, replacement, failure, and destroy path would need a proven matching release. The exact target-kernel semantics remain the gating evidence.

Additional teardown question retained as unresolved: the JM queue-destroy hunk in the pinned patch has a bounded vk_sync_wait only under PAN_ARCH == 9, so that wait is not compiled for the Redmi G52 arch7 path. The generic vk_queue_finish() must not be assumed to provide GPU-idle semantics; its exact pinned Mesa implementation and Vulkan device-teardown preconditions need separate verification before this is classified as a defect. No queue teardown behavior was changed.

Verification boundary: static inspection of the pinned patch only. No runtime source was edited, no build or CI was run, and no WCP/APK was produced or installed.


### 12.14. 2026-12-23 — JM queue teardown wait: Vulkan contract check

The teardown question from section 12.13 was checked against the Vulkan device-destruction contract. The Khronos vkDestroyDevice reference states that vkDeviceWaitIdle can be used to ensure no work is active and places responsibility for destroying the device's child objects on the application; it does not define vkDestroyDevice as an implicit device-idle wait (https://docs.vulkan.org/refpages/latest/refpages/source/vkDestroyDevice.html).

Disposition:

- The absence of the extra two-second queue-sync wait under PAN_ARCH == 7 is not, by itself, a PanVK correctness defect. A valid application must gate device destruction with vkDeviceWaitIdle when it needs to ensure no work remains active.
- The PAN_ARCH == 9 bounded wait is a defensive teardown measure in that path, not evidence that arch7 is required to perform an implicit wait.
- Generic vk_queue_finish() host-submit cleanup must not be mistaken for a GPU-idle primitive, but the Vulkan contract means that this observation alone does not establish a driver bug.
- Keep this as a documented non-finding unless a separate valid-usage path demonstrates that PanVK itself frees or unmaps a resource while submitted work may still legally reference it after the required idle gate.

No source change or test was needed for this disposition. The remaining priority is atom-ID generation/lifetime and sync fan-out, not adding an unconditional teardown stall.


### 12.15. 2026-12-23 — Redmi 14C vendor-kernel source availability check

The exact-source search was extended to Xiaomi's public kernel-source repository. Its Redmi 14C (codename lake) source-release request, issue #41071, is still OPEN (last updated 2026-09-14; no closed date): https://github.com/MiCode/Xiaomi_Kernel_OpenSource/issues/41071. The request explicitly states that Redmi 14C kernel source is missing from the public Xiaomi Kernel OpenSource repository.

Disposition:

- No public Redmi 14C vendor kernel source was found for the device's reported 6.6.118-android15-8 build. Therefore exact r49 JM dependency semantics cannot currently be proven from a matching source tree.
- Public GKI 6.6.89 material for the lake platform is not a substitute for the device's 6.6.118 vendor build and must not be used to claim exact target-kernel equivalence.
- Keep the public Bifrost r44p0 comparison explicitly labeled as comparative evidence only. The source-version gap is a real external blocker, not an invitation to guess the kernel's behavior.
- Continue with PanVK-side source analysis and host tests that do not assume undocumented kernel semantics. Do not introduce a runtime ownership fix based solely on r44p0 behavior.


### 12.16. 2026-12-24 — G52 JM overlap default contradicts conservative roadmap

A targeted re-read of the pinned JM source patch found a configuration mismatch that changes how the existing no-waiter dependency finding must be prioritized.

1. `panvk_overlap_enabled()` initializes `on` as `!(e && e[0] == '0')`. With `PANVK_OVERLAP` unset, empty, or set to any value other than a string beginning with `0`, the helper returns true. Its source comment explicitly says `PANVK_OVERLAP=0: off`.
2. The helper is called directly by both `v67_ov` in the V/T path and `frag_ov` in the fragment path. These conditions are not wrapped in a `PAN_ARCH == 9` guard. The JM source is compiled for arch7 as well as arch9 in the pinned Meson configuration, so the G52 arch7 path is affected.
3. In the warmed-up V/T path with a following fragment, `kbase_kmod_job_submit_dep(..., no_waiter=true)` is used. The returned V/T atom is still written to `last_vtc_atom`; when overlap is enabled, later work can use that ID as a dependency. The host event handler clears a completed zero-waiter slot immediately. This activates the stale dependency scenario already described by finding 23 under the helper's default configuration.
4. `dep_type()` only uses the current-submit bitset under `#if PAN_ARCH == 9`; on Redmi arch7, cached dependencies are submitted as ORDER. Thus the likely stale-ID consequence on arch7 is an unintended wait/serialization against a reused active atom, not DATA-style error propagation. It is still unsafe and can affect latency/progress; this does not establish a device reproduction.
5. The roadmap previously described G52 overlap as disabled/conservative. That statement was not supported by the pinned source default and is corrected here: a conservative G52 runtime must explicitly set `PANVK_OVERLAP=0`, unless a separate verified launcher/build configuration overrides the environment. No such override was established in this audit pass.

Finding 48. **The pinned G52 JM overlap helper enables overlap by default despite the roadmap's conservative-default claim.** The configuration mismatch means the no-waiter `last_vtc_atom` dependency path is not safely described as opt-in. This is a source-default finding, not proof that the user's current runtime environment leaves the variable unset. Runtime environment capture is required before attributing any observed artifact or performance behavior to this path.

Required correction before any performance experiment:

- Keep `PANVK_OVERLAP=0` explicitly in the G52 baseline/test launcher until the ownership model and generation-safe dependency contract are implemented.
- Do not change the helper default to false in isolation until the active packaging/launcher environment and all intended arch9 behavior are checked; a runtime override is sufficient for a controlled conservative baseline.
- Add a host test for unset/empty/`0`/`1` values and verify both V/T and fragment overlap gates on PAN_ARCH 7 and 9.
- Update runtime test metadata to record the effective environment. Never infer the actual device setting from source defaults alone.

Verification boundary: static source and roadmap comparison only. No driver source was changed, no build or CI was run, no WCP/APK was produced, and no device environment was inspected.



### 12.17. 2026-12-26 — Effective Redmi build chain resolves G52 overlap default

The packaging/build path was traced from the Redmi entry point instead of treating the pinned base patch as the final source:

1. `scripts/build-redmi14c.sh` calls `scripts/prepare-tree.sh`, then `scripts/build-android.sh`, then `scripts/package-winlator-wcp.sh`.
2. `scripts/prepare-tree.sh` checks out pinned Mesa `a379b735`, applies `patches/base/zenithblue-jm-v7-series-on-mesa-a379b735.patch`, then runs `git am -q "$ROOT"/patches/00*.patch`. This glob includes `patches/0004-panvk-jm-make-PANVK_OVERLAP-opt-in-on-Bifrost-tiler-.patch`; it is not an orphan patch.
3. Patch 0004 changes both JM `panvk_overlap_enabled()` implementations to `PAN_ARCH < 9 ? (e && e[0] == '1') : !(e && e[0] == '0')`. It also changes the G52 v7 knob helper and split-heap gate to opt-in. Thus on PAN_ARCH 7, unset, empty, `0`, and other non-`1` values disable overlap; only a value beginning with `1` enables it. Arch9 retains the previous opt-out behavior.
4. The Redmi workflow invokes this same `scripts/build-redmi14c.sh` entry point. The WCP wrapper packages the ZIP but does not itself alter driver environment defaults.
5. Patch 0005 adds a constructor-based environment-file loader for `/sdcard/Download/panvk_env.txt`. It accepts `PANVK_*`, `PAN_*`, and `MESA_*` entries and calls `setenv(..., overwrite=0)`, preserving an already-present process environment variable. The checked-in example file documents this path and also mentions the app-private Winlator path; the exact support for that second path must be confirmed against the complete later patch stack before relying on it.

Correction to finding 48 and section 12.16:

- The earlier conclusion that the *effective Redmi build* enables G52 overlap by default was incorrect because it stopped at the pinned base source and did not follow the repository's subsequent patch-application step.
- Finding 48 remains valid only as a **base-source default/configuration mismatch**. It is not a defect in the final source produced by the current Redmi build script: patch 0004 explicitly makes Bifrost overlap opt-in.
- Therefore the conservative G52 default is already implemented in the checked-in build chain. An explicit `PANVK_OVERLAP=0` is redundant for a clean build from this branch, though it can still be used to make test metadata explicit. Do not describe this as a required fix.
- The previous instruction to treat the runtime default as enabled is superseded. Do not attribute any device artifact or observed performance to default-on overlap without evidence that the tested binary predates patch 0004 or that its environment explicitly sets `PANVK_OVERLAP=1`.
- The build workflow is configured to trigger on `redmi14c-dev` pushes, not this audit branch. This is a workflow trigger detail only; no workflow was run and no claim is made that the current audit branch has a built artifact.

Verification boundary: static inspection of the exact scripts, workflow, patch 0004, patch 0005, environment example, and Winlator notes in `redmi14c-jm-safety-audit`. No source code or runtime behavior was changed, no build or CI was run, no WCP/APK was produced, and no device test was performed.
