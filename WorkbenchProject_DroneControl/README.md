# CIE7 Drone Control

Своя система контроля дронами для Arma Reforger, замена `CIE_DroneSystem`.

- Конфиг-каталог дронов (`.conf`) вместо хардкода в `.et`
- Рабочее UI меню с **кликабельной выдачей** (а не radial actions)
- Персистентный кулдаун между реконнектами (через `SCR_PlayerController` modded class)
- Сток на станцию + автоматический respawn по таймеру
- Гейтинг по званию + по фракции (whitelist массивом ключей)
- Лог в серверную консоль при каждой выдаче
- Локализация EN/RU/UA
- FPV-сессии управления: пульт + очки + дрон, server-authoritative input, autoland при дисконнекте, восстановление по UID

## Зависимости

- `58D0FB3206B6F859` — ArmaReforger (core)

Жёсткая зависимость от `CIE_DroneSystem`, `Realistic Combat Drones` и CIE scripts **намеренно убрана** — логика контроля полностью своя.

Опционально для визуальных wrapper-prefab'ов:

- `673D64178BAC74A9` — **CIE Drones** (только модели/меши/визуальные rotor/payload prefabs)

Если CIE Drones не загружен на сервере, core FPV-скрипты всё равно компилируются, но CIE visual wrapper-prefab'ы не смогут найти mesh/rotor ресурсы.

## Установка

1. Скопировать всю папку `WorkbenchProject_DroneControl` в любое место (можно прямо рядом с `WorkbenchProject` для CIE7 Gear).
2. Открыть Arma Reforger Tools → Workbench.
3. Project → Open Project → выбрать `addon.gproj` из этой папки.
4. Workbench построит `resourceDatabase.rdb` автоматически при первом импорте.
5. Дать Workbench проиндексировать все скрипты, конфиги и лейауты. Проверить что в Resource Browser появились:
   - `Prefabs/Stations/CIE7_DC_DroneArsenalStation.et`
   - `Configs/EntityCatalog/Drones/CIE7_DC_DefaultCatalog.conf`
   - `UI/layouts/DroneArsenal/CIE7_DC_ArsenalMenu.layout` и `..._Slot.layout`
6. Открыть `CIE7_DC_DroneArsenalStation.et`. В компоненте `CIE7_DC_DroneArsenalComponent` поле `m_sCatalogResource` должно ссылаться на `CIE7_DC_DefaultCatalog.conf`. Если ссылка красная — перетащить вручную из Resource Browser. (GUID был зашит вручную; если Workbench сгенерировал свой при импорте — пересвязать).
7. Build addon (Project → Build).
8. Для чистой системы управления достаточно vanilla + CIE7 Drone Control. Для готовых CIE visual wrappers дополнительно загрузить CIE Drones.

## Использование на карте

- Открыть World Editor.
- Перетащить `CIE7_DC_DroneArsenalStation.et` куда нужна точка выдачи.
- (Опционально) Дублировать prefab станции и подменить в каждом дубле `m_sCatalogResource` на свой `.conf` каталог — так получаются разные ассортименты на разных базах/секторах.

## Создание нового каталога

1. Скопировать `CIE7_DC_DefaultCatalog.conf` → `CIE7_DC_MyCatalog.conf`.
2. Открыть в Workbench (двойной клик в Resource Browser) либо в текстовом редакторе.
3. Заменить `m_sCatalogId` и `m_sDisplayName`.
4. Добавить/удалить `CIE7_DC_DroneItemConfig` записи. Каждая запись:
- `m_sPrefab` — ResourceName нашего wrapper-дрона (`Prefabs/Drones/CIE7_FPV/...`) либо любой другой prefab с `CIE7_DC_FPVDroneComponent`.
   - `m_sDisplayNameKey` — `#KEY` из локализации, или пусто чтобы UIInfo взял имя из prefab.
   - `m_sCooldownId` — уникальный ключ кулдауна. Если несколько entries делят `cooldownId`, кулдаун у них общий (удобно для US/USSR версий одной сущности).
   - `m_iCooldownSeconds` — per-player кулдаун.
   - `m_iStockCount` — сток на станцию. `-1` = бесконечно.
   - `m_iStockReplenishSec` — сек на восстановление одной единицы (0 = не восстанавливается).
   - `m_eMinRank` — `PRIVATE / CORPORAL / SERGEANT / LIEUTENANT / CAPTAIN / MAJOR`.
   - `m_aAllowedFactions` — массив строк ключей фракций. Пустой = все.
   - `m_iSortPriority` — порядок в UI (меньше = выше).

## Архитектура

```
Player ──click slot──► CIE7_DC_ArsenalSlotUI.OnClick
                          │
                          ▼
                      CIE7_DC_ArsenalMenuUI.OnSlotClicked
                          │
                          ▼
                      CIE7_DC_DroneArsenalComponent.ClientRequestTake (RPC ask, server)
                          │
   ─── SERVER ───────────────────────────────────────────
                          ▼
                      TryTake() — проверки (rank, faction, cooldown, stock, inventory)
                          │
                          ▼
                  Spawn prefab → SCR_PlayerController.DC_SetCooldown
                          │
                          ▼
                  DC_RouteTakeResult (RPC do, owner-only)
   ─── CLIENT ───────────────────────────────────────────
                          ▼
                  CIE7_DC_DroneArsenalComponent.HandleTakeResultClient
                          │
                          ▼
                  CIE7_DC_ArsenalMenuUI.OnTakeResult → update status + slot refresh
```

Кулдаун живёт на `SCR_PlayerController` (modded class) с RPC синхронизацией Server→Owner. При дисконнекте `CIE7_DC_CooldownManager` снимает snapshot, при ре-коннекте обратно hydrate'ит. Менеджер живёт на `SCR_BaseGameMode` через modded class.

## Что НЕ сделано (стоит добавить позже)

- Чат-broadcast логов конкретно админам (сейчас только серверный лог).
- Persistent storage на диск/БД (сейчас manager хранит in-memory, переживает реконнект но не серверный рестарт).
- Whitelist по группам/ролям (сейчас только rank + faction).
- Кнопка "забрать обратно" / возврат для отмены в течение N сек.
- Admin RCON команда сброса кулдауна.
- Поиск/фильтр в UI меню (актуально на больших каталогах).
- Привязка к экономике / тикетам.

## Файлы

```
WorkbenchProject_DroneControl/
├── addon.gproj
├── README.md                                                ← этот файл
├── Configs/
│   └── EntityCatalog/Drones/CIE7_DC_DefaultCatalog.conf     ← пример каталога
│   └── EntityCatalog/Drones/CIE7_DC_FPVControlCatalog.conf  ← CIE visual wrappers + наша flight logic
├── Localization/
│   ├── CIE7_DC.st
│   ├── CIE7_DC.en_us.conf
│   ├── CIE7_DC.ru_ru.conf
│   └── CIE7_DC.uk_ua.conf
├── Prefabs/
│   └── Stations/CIE7_DC_DroneArsenalStation.et              ← prefab станции
│   └── Drones/CIE7_FPV/*.et                                 ← wrapper-дроны под CIE модели
├── UI/
│   └── layouts/DroneArsenal/
│       ├── CIE7_DC_ArsenalMenu.layout
│       └── CIE7_DC_ArsenalSlot.layout
└── Scripts/Game/DroneControl/
    ├── Catalog/
    │   ├── CIE7_DC_DroneItemConfig.c
    │   └── CIE7_DC_DroneCatalogConfig.c
    ├── Cooldown/
    │   ├── CIE7_DC_PlayerControllerHook.c                   ← modded SCR_PlayerController
    │   ├── CIE7_DC_CooldownManager.c
    │   └── CIE7_DC_GameModeHook.c                           ← modded SCR_BaseGameMode
    ├── Station/
    │   ├── CIE7_DC_DroneArsenalComponent.c
    │   └── CIE7_DC_OpenArsenalAction.c
    ├── UI/
    │   ├── CIE7_DC_ArsenalMenuUI.c
    │   └── CIE7_DC_ArsenalSlotUI.c
    └── Logging/
        └── CIE7_DC_AdminLog.c
    └── FPV/
        ├── CIE7_DC_FPVTypes.c
        ├── CIE7_DC_FPVControlSettings.c
        ├── CIE7_DC_FPVSession.c
        ├── CIE7_DC_FPVSessionManager.c
        ├── CIE7_DC_FPVDroneComponent.c
        ├── CIE7_DC_FPVControllerComponent.c
        ├── CIE7_DC_FPVGogglesComponent.c
        ├── CIE7_DC_FPVConnectAction.c
        ├── CIE7_DC_FPVDisconnectAction.c
        └── CIE7_DC_FPVPlayerControllerHook.c
```

## Mod GUID

`68C1E70000000002` — зарезервирован под серию CIE7.

## FPV Control (первый слой)

FPV работает гибридно: не зависит от закрытой `VehicleHelicopterSimulation`, но повторяет ванильную модель управления вертолётом через собственный `CIE7_DC_FPVControllerComponent`. Как и `SCR_HelicopterControllerComponent`, пульт сам владеет input listener'ами и action mapping:

- `HelicopterCollectiveIncrease/Decrease` → throttle
- `HelicopterCyclicForward/Back` → pitch
- `HelicopterCyclicLeft/Right` → roll
- `HelicopterAntiTorqueLeft/Right` → yaw

Минимальная сборка prefab'ов:

1. На FPV-дрон добавить `RplComponent` + `CIE7_DC_FPVDroneComponent` + `CIE7_DC_FPVConnectAction` + `CIE7_DC_FPVDisconnectAction`.
2. На пульт добавить `RplComponent` + `CIE7_DC_FPVControllerComponent` + `CIE7_DC_FPVConnectAction` + `CIE7_DC_FPVDisconnectAction`.
3. На очки добавить `CIE7_DC_FPVGogglesComponent` + `CIE7_DC_FPVConnectAction` + `CIE7_DC_FPVDisconnectAction`.
4. Игрок сначала активирует пульт, потом очки, потом дрон.

При дисконнекте пилота `CIE7_DC_FPVSessionManager` переводит дрон в `FAILSAFE_AUTOLAND`. Сессия остаётся привязанной к UID игрока на время `m_iReconnectRecoverySeconds` из `Configs/DroneControl/CIE7_DC_FPVControlSettings.conf`; при реконнекте игрок получает recoverable-состояние и может снова подключиться к этому же дрону.

## CIE Flight Profiles

`Prefabs/Drones/CIE7_FPV/` содержит wrapper-дроны под CIE модели, но без чужой control logic:

- `CIE7_DC_FPV_OG7_Light.et` — лёгкий FPV: высокая горизонтальная скорость, резкий yaw, быстрый climb.
- `CIE7_DC_FPV_PG7_Heavy.et` — FPV с тяжёлым PG/RPG подвесом: ниже climb, больше инерция, медленнее yaw.
- `CIE7_DC_Mavic_Dropper_Light.et` — Mavic dropper: плавный, медленнее FPV, стабильнее для наблюдения.
- `CIE7_DC_Mavic_RGD_Medium.et` — Mavic с RGD: заметно тяжелее и менее отзывчивый.
- `CIE7_DC_Vampire_TM62_Heavy.et` — тяжёлый TM-62/Vampire: инертный, слабый climb, широкий разворот.
- `CIE7_DC_DJIS2000_TM62_Heavy_RU.et` — RU тяжёлая платформа: ещё медленнее yaw и climb.

Реализм задаётся прямо на `CIE7_DC_FPVDroneComponent`:

- `m_fFrameMassKg`
- `m_fPayloadMassKg`
- `m_fAgility`
- `m_fMaxHorizontalSpeed`
- `m_fMaxClimbSpeed`
- `m_fHorizontalAcceleration`
- `m_fVerticalAcceleration`
- `m_fYawRateDegPerSec`

Чем тяжелее подвес, тем ниже `agility`, acceleration, climb и yaw. Скрипт не телепортирует entity: он сглаживает velocity через vanilla `Physics`.

Ограничения первой версии:

- Камера пока подготовлена как FPV-mode state без финального HUD/CameraManager takeover.
- Проверка наличия пульта/очков сделана через pairing-флаги на `SCR_PlayerController`, потому что в открытых скриптах нет безопасного inventory enumeration API.
- Autoland использует доступный `Physics.SetVelocity`; полноценный AGL raycast можно добавить после Workbench/API проверки.
