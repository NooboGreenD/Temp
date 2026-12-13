# Структура, разработка и тесты

[← К документации](README.md) · [Проверка в редакторе →](EDITOR_CHECKLIST.md)

## Структура

```text
Plugins/MedievalVillage/
  MedievalVillage.uplugin
  Content/.gitkeep
  Source/
    MedievalVillage/
      MedievalVillage.Build.cs
      Public/
        MedievalVillageActor.h
        MedievalVillageLayout.h
        MedievalVillageCanonical.h
        MedievalVillageParameters.h
        MedievalVillageTypes.h
        PCGMedievalVillageSettings.h
      Private/
        MedievalVillageActor.cpp
        MedievalVillageModule.cpp
        PCGMedievalVillageSettings.cpp
    MedievalVillageEditor/
      MedievalVillageEditor.Build.cs
      Public/MedievalVillageAssetBuilder.h
      Private/
        MedievalVillageAssetBuilder.cpp
        MedievalVillageEditorModule.cpp
        MedievalVillagePrimitiveBuilder.cpp
        MedievalVillagePrimitiveBuilder.h
```

- `MedievalVillageLayout.h`: переносимое ядро C++17; зависит только от стандартной библиотеки, строит список ролей, трансформов и семян; используется и Unreal-узлом, и самостоятельными тестами.
- `MedievalVillageCanonical.h`: инфраструктура, геометрия, районы и 16 дополнительных HOE_U-пресетов.
- `MedievalVillageTypes.h`: Blueprint-отражаемый enum. Числовые значения должны совпадать с `EFormat` в kernel.
- `MedievalVillageActor.h/.cpp`: публичные свойства, Blueprint API, настройка PCG instance, editor generation и bounds.
- `PCGMedievalVillageSettings.h/.cpp`: PCG settings/element; метаданные, выбор мешей/материалов и преобразование координат в world space.
- `MedievalVillageParameters.h`: централизованные FName, пути ассетов и атрибутов.
- `MedievalVillageAssetBuilder.cpp`: создание `uasset` в проекте, графа и Blueprint; стандартный граф мигрируется аддитивно, существующие файлы не перезаписываются.
- `MedievalVillagePrimitiveBuilder.cpp`: куб, цилиндр и конус, UV, нормали, касательные, материал и collision.
- `MedievalVillageEditorModule.cpp`: отложенный автозапуск и консольная команда `Village.CreateAssets`.

## Самостоятельные тесты

В корне репозитория:

```bash
bash tests/run_tests.sh
# Альтернатива: CXX=clang++ bash tests/run_tests.sh
```

Требования: C++17-компилятор (`g++` по умолчанию), Python 3, Git. Скрипт собирает `tests/layout_tests.cpp` с `-Wall -Wextra -Wpedantic -Werror -O2`, запускает автономные тесты ядра, затем `tests/check_integration.py`. Временные бинарники удаляются; Python не требует сторонних пакетов. Статическая проверка также сравнивает 10 исходных PNG с `HEAD`.

Тесты ядра проверяют:

- 39 форматов: индексы, дефолтные количества домов/районов, радиусы, этажи, ненулевой выход, конечные трансформы и положительный масштаб.
- Детерминированность: одинаковые входы дают одинаковые роли, трансформы, семена и районы; другой seed меняет seed точек и jitter.
- Исходную деревню: 8 домов, 2 дороги, центральная площадь, крыши, двери/окна, башня, колодец, 12 деревьев, props, Vein.
- Сценарии `HouseCount = 0`, `bInclude* = false`, замена целых мешей, плотные города, нестандартные входы и `NaN`/`Infinity`.
- Водную инфраструктуру, рельсы, часовни, доки, террасы, district metadata и многоэтажность.

Статическая интеграционная проверка сверяет:

- Порядок `EFormat` и отражённого enum; 66 параметров графа, 39 мешей и 14 feature-флагов.
- Соответствие Actor → PCG settings и именованные параметры/метаданные, Blueprint API, создание ассетов и неизменность PNG.

Эти проверки не заменяют Unreal Editor, UBT, компиляцию/загрузку Blueprint и визуальную проверку. В текущем окружении Unreal Editor и `.uproject` отсутствуют.

## Изменение плагина

1. Если добавляете формат, обновите `EFormat`, отражённый `EVillageSettlementFormat`, `DefaultHouses`, `DefaultRadius`, `DefaultDistricts`, `PlotFor`, инфраструктуру, тесты и [список форматов](FORMATS.md).
2. Если добавляете публичный параметр, обновите Actor, PCG settings, `MedievalVillageParameters.h`, `ConfigurePCG()` в Actor, `GetGraphParameters()` и defaults в asset builder. Добавьте getter/миграцию существующего стандартного графа через `IsUpgradeParameter`, `GraphHasRequiredParameters` и `UpgradeGraph`.
3. Если добавляете роль или меш, обновите `ERole`, `RoleName`, `ResolveMesh`, `ResolveMaterial`, а при необходимости — Actor/PCG и документацию.
4. Не меняйте исходные PNG; они не являются зависимостями плагина. `.gitignore` исключает UE-артефакты `Binaries`, `Intermediate`, `Saved` и `DerivedDataCache`.
5. После изменений запустите `bash tests/run_tests.sh`, затем [чек-лист в Unreal Editor](EDITOR_CHECKLIST.md).
