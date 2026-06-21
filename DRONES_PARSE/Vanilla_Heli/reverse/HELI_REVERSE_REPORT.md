# Arma Reforger — Helicopter Engine Reverse Report

Сводка по парсингу ванильных скриптов вертолётов из `addons/data/data007.pak`
и реверсу нативных биндингов из `ArmaReforgerSteam.exe`.

Все RVA = от image base `0x140000000`.

---

## 1. Скрипты (data007.pak → extracted)

Скрипты **не зашифрованы** — обычный текст. Извлечены через `PakInspector extract -f <path>` (нужны back-slash в путях из-за `Path.Combine` под Windows).

### Game-side (логика, можно модить через `modded class`)

| Файл | Размер | Что делает |
|---|---|---|
| `scripts/GameCode/Vehicle/SCR_HelicopterControllerComponent.c` | 4.5 KB | Биндинг клавиш фар (`HelicopterLightsTaxiToggle`, `HelicopterLightsLandingToggle`), выбор `CollectiveMode` под device type (Gamepad/Joystick/Keyboard) |
| `scripts/Game/Components/Damage/SCR_HelicopterDamageManagerComponent.c` | 4.8 KB | `SCR_RotorHitZone` → `RotorSetForceScaleState`/`RotorSetTorqueScaleState`, расчёт `m_fRotorsEfficiency`, отключение CONTACT mask на wreck'е |
| `scripts/Game/Components/VehicleSoundComponent/SCR_HelicopterSoundComponent.c` | 7.9 KB | Сигналы `SpeedToCamera`, `Distance`, `AltitudeAGL`, `MainRotorRPMScaled`, `DamageState`, `RotorMainDamageState`. Звук wash rotor при высоте < 50м |
| `scripts/Game/Components/SCR_HelicopterCinematicFlyComponent.c` | 2.2 KB | Cinematic режим: `EngineStart()` + `SetThrottle(1)` + pulse velocity kick |
| `scripts/Game/Cinematics/HelicopterCinematicTrack.c` | 2.9 KB | Cutscene track для cinematic камер |
| `scripts/Game/Weapon/Sights/SCR_HelicopterCollimatorSightComponent.c` | 7.9 KB | Прицел коллиматорный для UH-1H gunship |
| `scripts/Game/UserActions/SCR_HelicopterEngineAction.c` | 2.6 KB | UserAction старт/стоп двигателя (через `startingSequence` signal) |
| `scripts/Game/UserActions/SCR_HelicopterHoverAction.c` | 1.0 KB | UserAction toggle autohover, `SOUND_AUTOHOVER_ON`/`OFF` |
| `scripts/Game/UI/HUD/VehicleInfo/SCR_HZInfoHeli.c` | 1.8 KB | HUD info hitzone heli |
| `scripts/Game/UI/HUD/VehicleInfo/SCR_HZInfoEngineHeli.c` | 0.5 KB | HUD info двигатель |
| `scripts/Game/UI/HUD/VehicleInfo/SCR_HZInfoGearboxHeli.c` | 53 B | HUD info gearbox (пустой override) |
| `scripts/Game/UI/HUD/VehicleInfo/SCR_VInfoParkingBrakeHeli.c` | 1.9 KB | HUD parking brake info |

### Generated (auto-gen API headers; tело в C++ движке)

| Файл | Объявляет |
|---|---|
| `scripts/Game/generated/Vehicle/VehicleHelicopterSimulation.c` | **16 proto external** функций (см. §2) |
| `scripts/Game/generated/Vehicle/VehicleHelicopterSimulationClass.c` | `class : VehicleBaseSimulationClass` (пустой) |
| `scripts/Game/generated/Vehicle/HelicopterControllerComponent.c` | **10 proto external** + event `OnPrepareControls` |
| `scripts/Game/generated/Vehicle/HelicopterControllerComponentClass.c` | `class : VehicleControllerComponentClass` (пустой) |
| `scripts/Game/generated/Buildings/HelipadComponent.c` | **5 proto external** |
| `scripts/Game/generated/Buildings/HelipadComponentClass.c` | пустой |
| `scripts/Game/generated/Components/HelicopterAutopilotHelperComponent.c` | **OBSOLETE** wrapper |
| `scripts/Game/generated/Components/NwkHeliMovementComponent.c` | **2 proto external** (network sync) |
| `scripts/Game/generated/AI/AIHelicopterMovementComponent.c` | extends `AIFlyingMovementComponent` (пустой override) |

---

## 2. Proto external = «зашифрованные» функции

`proto external` означает что **тело реализовано в C++ движке** (`ArmaReforgerSteam.exe`), скрипт видит только сигнатуру. Это и есть тo что нужно реверсить.

### `class VehicleHelicopterSimulation : VehicleBaseSimulation`

```c
proto external void   SetThrottle(float in);            //  0..1
proto external void   EngineStart();
proto external void   EngineStop();
proto external bool   EngineIsOn();
proto external int    RotorCount();
proto external void   RotorSetForceScaleState(int rotorIdx, float forceScale);   // 0..1, использует SCR_RotorHitZone
proto external void   RotorSetTorqueScaleState(int rotorIdx, float torqueScale);
proto external void   RotorGetTransform(int rotorIdx, out vector transform[4]);
proto external void   RotorGetAxis(int rotorIdx, out vector axis);
proto external float  RotorGetRadius(int rotorIdx);
proto external SpinDirection RotorGetSpinDirection(int rotorIdx);
proto external float  RotorGetRPMTarget(int rotorIdx);
proto external float  RotorGetRPM(int rotorIdx);
proto external RotorState RotorGetState(int rotorIdx);  // static / spinning / destroyed
proto external LandingGearType LandingGearGetType();
proto external float  GetAltitudeAGL();                 // detected via terrain ray-cast
```

### `class HelicopterControllerComponent : VehicleControllerComponent`

```c
proto external VehicleHelicopterSimulation GetSimulation();
proto external CollectiveMode  GetCollectiveMode();
proto external void            SetCollectiveMode(CollectiveMode collectiveMode);
proto external EInputDeviceType GetCollectiveInputType();
proto external bool            GetWheelBrake();
proto external bool            GetPersistentWheelBrake();
proto external void            SetPersistentWheelBrake(bool newValue);
proto external bool            GetAutohoverEnabled();
proto external void            SetAutohoverEnabled(bool enabled);
event void OnPrepareControls();   // callback, native fires before input collected
```

### `class HelipadComponent : GameComponent`

```c
proto external bool   IsOccupied();
proto external void   SetOccupant(IEntity heli);
proto external float  GetLandingRadius();
proto external float  GetLandingAngle();        // model/bone-space CW, -1 = land any angle
proto external void   GetLandingTransform(out vector outWorldMatrix[4]);
```

### `class NwkHeliMovementComponent : NwkMovementComponent`

```c
proto external void SetAllowance(bool speedScaledDistance, float distance, float angle, float linearVelocity, float angularVelocity);
proto external void SetPrediction(bool turnOn);
```

---

## 3. Engine-side classes (из RTTI typedescr scan exe)

RVA = смещение от image base `0x140000000`.

### Type descriptors (`.?AV...@gamecode@@`) — anchor для поиска vftable

| RVA | Mangled type | Демангл |
|---|---|---|
| `0x2018D38` | `.?AVVehicleHelicopterSimulation@gamecode@@` | `gamecode::VehicleHelicopterSimulation` |
| `0x2018D80` | `.?AVVehicleHelicopterSimulationClass@gamecode@@` | `...Class` |
| `0x2018CF0` | `.?AVVehicleHelicopterSimulationPrefabData@gamecode@@` | `...PrefabData` |
| `0x205CEE0` | `.?AV_VehicleHelicopterSimulation_Layout@gamecode@@` | **`...Layout`** — описание native-структуры для script reflection |
| `0x2019558` | `.?AVHelicopterControllerComponent@gamecode@@` | `gamecode::HelicopterControllerComponent` |
| `0x20195A0` | `.?AVHelicopterControllerComponentClass@gamecode@@` | `...Class` |
| `0x2019510` | `.?AVHelicopterControllerComponentPrefabData@gamecode@@` | `...PrefabData` |
| `0x20154B0` | `.?AVHelicopterControllerComponentSerializer@gamecode@@` | RPC serializer |
| `0x2019470` | `.?AVHelicopterAutopilotHelperComponent@gamecode@@` | OBSOLETE helper |
| `0x201C090` | `.?AVNwkHeliMovementComponent@gamecode@@` | network sync |
| `0x2063D40` | `.?AV_NwkHeliMovementComponent_Layout@gamecode@@` | native layout |
| `0x2009908` | `.?AVHelipadComponent@gamecode@@` | helipad |
| `0x20098C8` | `.?AUHelipadComponentPrefabData@gamecode@@` | (struct, `U` префикс) |
| `0x2017AB8` | `.?AVVehiclePartRotor@gamecode@@` | rotor (vehicle part level) |
| `0x2018CA8` | `.?AVHelicopterRotorConfigClass@gamecode@@` | rotor config class |
| `0x200FF58` | `.?AVHelicopterClass@vhc@gamecode@@` | top-level Helicopter (vhc::gamecode) |
| `0x200FA60` | `.?AVHelicopterEngineClass@vhc@gamecode@@` | engine |
| `0x200FAA0` | `.?AVHelicopterHullClass@vhc@gamecode@@` | hull |
| `0x200FB10` | `.?AVHelicopterRotorClass@vhc@gamecode@@` | base rotor |
| `0x200FB48` | `.?AVHelicopterRotorMainClass@vhc@gamecode@@` | main rotor |
| `0x200FB88` | `.?AVHelicopterRotorTailClass@vhc@gamecode@@` | tail rotor |
| `0x200FAD8` | `.?AVRotorPositionClass@vhc@gamecode@@` | rotor position |
| `0x2004B68` | `.?AVAIHelicopterMovementComponent@ailib@@` | AI movement (ailib namespace!) |
| `0x2004BA8` | `.?AVAIHelicopterMovementComponentClass@ailib@@` | + class |

### Registrators (регистрируют классы в RTTI/script system)

| RVA | Класс |
|---|---|
| `0x205CF30` | `VehicleHelicopterSimulationClassRegistrator` |
| `0x205CE80` | `VehicleHelicopterSimulationPrefabDataClassRegistrator` |
| `0x205DF60` | `HelicopterControllerComponentClassRegistrator` |
| `0x205DF00` | `HelicopterControllerComponentPrefabDataClassRegistrator` |
| `0x20583B0` | `HelicopterControllerComponentSerializerClassRegistrator` |
| `0x205DE50` | `HelicopterAutopilotHelperComponentClassRegistrator` |
| `0x2063D80` | `NwkHeliMovementComponentClassRegistrator` |
| `0x2044520` | `HelipadComponentClassRegistrator` |
| `0x20444D0` | `HelipadComponentPrefabDataClassRegistrator` |
| `0x205ACF0` | `VehiclePartRotorClassRegistrator` |
| `0x205CF80` | `HelicopterRotorConfigClassBaseClassRegistrator` |
| `0x20519C0` | `HelicopterClassBaseClassRegistrator` (vhc) |
| `0x2051230` | `HelicopterEngineClassBaseClassRegistrator` |
| `0x2051280` | `HelicopterHullClassBaseClassRegistrator` |
| `0x20512D0` | `RotorPositionClassBaseClassRegistrator` |
| `0x2051320` | `HelicopterRotorClassBaseClassRegistrator` |
| `0x2051370` | `HelicopterRotorMainClassBaseClassRegistrator` |
| `0x20513C0` | `HelicopterRotorTailClassBaseClassRegistrator` |
| `0x205D048` | `RotorStateRegistrator` (enum) |
| `0x205DFB0` | `CollectiveModeRegistrator` (enum) |
| `0x20444D0` | `HelipadComponentPrefabDataClassRegistrator` |
| `0x203DB80` | `AIHelicopterMovementComponentClassRegistrator` (ailib) |

### Special

| RVA | Что |
|---|---|
| `0x205D0D0` | `InvokerLambda<lambda_1>@?1??UpdateAnims@VehicleHelicopterSimulation` — **lambda внутри `UpdateAnims`** (вращение rotor'ов) |
| `0x2063DD0` | `RpcPtr<NwkHeliMovementComponent, GenericArray<HelicopterMinimalMove>>` — **сетевой пакет движения** |
| `0x205DFF0` | `HelicopterControllerInputs` — **структура входных команд** |

---

## 4. Биндинги имён методов → engine impl

Эти строки лежат в `.rdata` и используются регистратором при регистрации `proto external`. Xref на строку из IDA приводит в регистратор, где рядом ставится указатель на native impl.

### VehicleHelicopterSimulation

| RVA strings | Метод | Сигнатура |
|---|---|---|
| `0x190FD30` | `RotorCount` | `int RotorCount()` |
| `0x190FD40` | `RotorSetForceScaleState` | `void(int,float)` |
| `0x190FD58` | `RotorSetTorqueScaleState` | `void(int,float)` |
| `0x190FD78` | `RotorGetTransform` | `void(int, out vector[4])` |
| `0x190FD90` | `RotorGetAxis` | `void(int, out vector)` |
| `0x190FDA0` | `RotorGetRadius` | `float(int)` |
| `0x190FDB0` | `RotorGetSpinDirection` | `SpinDirection(int)` |
| `0x190FDC8` | `RotorGetRPMTarget` | `float(int)` |
| `0x190FDE0` | `RotorGetRPM` | `float(int)` |
| `0x190FDF0` | `RotorGetState` | `RotorState(int)` |

(`SetThrottle`, `EngineStart`, `EngineStop`, `EngineIsOn`, `LandingGearGetType`, `GetAltitudeAGL` строк в exe не нашлось простым substring scan — либо склеены с soundex/hashing, либо лежат как часть длинной строки. Их регистратор находится через xref на `HelicopterControllerInputs` или `VehicleHelicopterSimulationClassRegistrator @ 0x205CF30`.)

### HelicopterControllerComponent

| RVA strings | Метод |
|---|---|
| `0x1917EC8` | `GetCollectiveMode` |
| `0x1917EE0` | `SetCollectiveMode` |
| `0x1917EF8` | `GetCollectiveInputType` |
| `0x1917F50` | `GetAutohoverEnabled` |
| `0x1917F68` | `SetAutohoverEnabled` |

### NwkHeliMovementComponent

| RVA | Метод |
|---|---|
| `0x19405A8` | `Rpc_USendMove_S` — серверная сторона приёма movement packet |
| `0x1940D80` | error string: `NwkHeliMovementComponent: Simulation component is missing. (%s)` |
| `0x1940DC0` | error string: `NwkHeliMovementComponent: Controller component is missing. (%s)` |

---

## 5. Input bindings (action keys, регистрируются в InputManager)

Эти строки используются скриптами через `GetGame().GetInputManager().AddActionListener(<name>, ...)`. В exe они лежат в `.rdata` и связаны с input-конфигом.

| RVA | Action name | Что |
|---|---|---|
| `0x194B2F8` | `HelicopterContext` | input context (активируется в кабине) |
| `0x194B310` | `HelicopterEngineStart` | hotkey start |
| `0x194B328` | `HelicopterEngineStop` | hotkey stop |
| `0x194B340` | `HelicopterCyclicForward` | pitch− |
| `0x194B358` | `HelicopterCyclicBack` | pitch+ |
| `0x194B370` | `HelicopterCyclicLeft` | roll− |
| `0x194B388` | `HelicopterCyclicRight` | roll+ |
| `0x194B3A0` | `HelicopterAntiTorqueLeft` | yaw− (педаль) |
| `0x194B3C0` | `HelicopterAntiTorqueRight` | yaw+ |
| `0x194B3E0` | `HelicopterCollectiveIncrease` | коллектив up |
| `0x194B400` | `HelicopterCollectiveDecrease` | коллектив down |
| `0x194B420` | `HelicopterWheelBrake` | тормоз шасси (hold) |
| `0x194B438` | `HelicopterWheelBrakePersistent` | persistent brake (parking) |
| `0x194B458` | `HelicopterAutohoverToggle` | toggle autohover |

---

## 6. Signal names (передаются в `SignalsManagerComponent` для анимаций / звука)

Из `SCR_HelicopterSoundComponent.c` и engine binding:

| RVA | Signal |
|---|---|
| `0x1910BB0` | `MainRotorAngle` |
| `0x1910BC0` | `MainRotorRPM` |
| `0x1910BD0` | `MainRotorRPMScaled` (0..1, использует звук wash rotor) |
| `0x1910BE8` | `MainRotorState` |
| `0x1910BF8` | `MainRotorCollective` |
| `0x1910C10` | `MainRotorCyclicForward` |
| `0x1910C28` | `MainRotorCyclicAside` |
| `0x1910C40` | `MainRotorLoad` |
| `0x1910C50` | `TailRotorAngle` |
| `0x1910C60` | `TailRotorRPM` |
| `0x1910C70` | `TailRotorRPMScaled` |
| `0x1910C88` | `TailRotorState` |
| `0x1910C98` | `TailRotorCollective` |
| — (game-side) | `SpeedToCamera`, `Distance`, `AltitudeAGL`, `DamageState`, `RotorMainDamageState`, `startingSequence` |

---

## 7. Что делать дальше — план полного реверса

1. **Загрузить `ArmaReforgerSteam.exe.i64` в IDA Pro** (у тебя установлен в `C:\tools\IDA pro\`).
2. **Запустить `ida-extract-helicopter.py`** (новый, в `reverse/` папке) — он автодополнит:
   - Vftable EA/RVA для всех 26 helicopter классов
   - Декомпиляцию первых 30 строк всех ctors + offset-writes (карта layout полей)
   - Биндинги имён методов → закрепляющая функция (Registrator body)
   - Вывод: `C:\tools\extracted-helicopter.json`
3. **Расшифровать struct layouts** через `_VehicleHelicopterSimulation_Layout` и `_NwkHeliMovementComponent_Layout` (они описаны как RTTI отдельно — IDA должна показать поля).
4. **Реверс `UpdateAnims` lambda** @ символ `InvokerLambda@?1??UpdateAnims@VehicleHelicopterSimulation` — это код который обновляет анимации rotor'ов (даст формулы привязки RPM → angle → signal).
5. **Реверс `Rpc_USendMove_S`** @ `0x19405A8` — расшифровка `HelicopterMinimalMove` struct (что синхронизируется по сети: position, velocity, rotation, control inputs).
6. **Реверс input handling** через ссылки на `HelicopterContext` (это `EInputContext` ID) и каждый `Helicopter<Action>` — найти `InputManager::CreateActionContext` вызов.

После шагов 1-2 у тебя будет JSON со всеми RVA. Дальше уже можно делать modded class что угодно или писать прямой call в `proto external` функции (которые теперь не "зашифрованные" а с известным адресом).

---

## 8. Зачем это всё нужно для CIE7 / своих модов

- **Своя система управления вертолётом** — теперь видна полная карта `proto external` API. Можно делать modded `SCR_HelicopterControllerComponent` с custom autopilot / FBW / damage.
- **Network throttling** — `NwkHeliMovementComponent.SetAllowance(...)` позволяет тюнить prediction tolerance для tickrate optimizations.
- **Кастомные сигналы** — добавлять свои signal names в анимационный граф для своих rotor моделей.
- **Helipad detection** — `HelipadComponent.GetLandingTransform` даёт точку и углы посадки → можно делать autoland AI поверх ванилы.
- **Перехват EngineStart/Stop** — через modded class на `SCR_HelicopterEngineAction` для добавления требования топлива / battery / CIE экономики.

---

## Файлы

```
DRONES_PARSE/Vanilla_Heli/
├── scripts/                                            # 21 .c файл (текст, читается напрямую)
│   ├── GameCode/Vehicle/SCR_HelicopterControllerComponent.c
│   ├── Game/Components/Damage/SCR_HelicopterDamageManagerComponent.c
│   ├── Game/Components/SCR_HelicopterCinematicFlyComponent.c
│   ├── Game/Components/VehicleSoundComponent/SCR_HelicopterSoundComponent.c
│   ├── Game/Cinematics/HelicopterCinematicTrack.c
│   ├── Game/Weapon/Sights/SCR_HelicopterCollimatorSightComponent.c
│   ├── Game/UI/HUD/VehicleInfo/SCR_HZInfo*Heli.c (3 файла)
│   ├── Game/UI/HUD/VehicleInfo/SCR_VInfoParkingBrakeHeli.c
│   ├── Game/UserActions/SCR_HelicopterEngineAction.c
│   ├── Game/UserActions/SCR_HelicopterHoverAction.c
│   └── Game/generated/...                              # 9 generated .c (proto external)
└── reverse/
    ├── exe_strings_heli.txt                            # 178 helicopter-related strings в exe с RVA
    ├── exe_vftable_heli.txt                            # пусто (vftable mangles вырезаны в release)
    ├── ida-extract-helicopter.py                       # автоэкстрактор для IDA Pro
    └── HELI_REVERSE_REPORT.md                          # этот файл
```
