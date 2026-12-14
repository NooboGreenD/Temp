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
        MedievalVillageGeometry.h
        MedievalVillageCanonical.h
        MedievalVillageLargeCity.h
        MedievalVillageEnvironment.h
        MedievalVillageDressing.h
        MedievalVillageTerrain.h
        MedievalVillageParameters.h
        MedievalVillageTypes.h
        PCGMedievalVillageSettings.h
      Private/
        MedievalVillageActor.cpp
        MedievalVillageModule.cpp
        MedievalVillageTerrain.cpp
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
- `MedievalVillageGeometry.h`: переносимая C++17 геометрия 68 архитектурных ассетов, 15 материалов, основной слот каждого меша, геометрические bounds и открытые проёмы; используется редактором и тестами.
- `MedievalVillageCanonical.h`: инфраструктура, геометрия, районы и 16 дополнительных HOE_U-пресетов.
- `MedievalVillageLargeCity.h`: крупные Валт/Пристань, распределение тысяч домов, бастионы, гавань, каналы и адаптивная плотность.
- `MedievalVillageEnvironment.h`: переносимая обработка сплайнов, историчной планировки, домов/деревьев, районных мешей, проекции и влияния на Landscape; SAT для ориентированных домов, spatial grid и совместное разрешение конфликтов.
- `MedievalVillageDressing.h`: пост-обработка свободного пространства после переноса домов; дворы с seed-вариантами и резервными позициями, общественные зоны, spatial grid для препятствий, распределение дорожного бюджета, болотные настилы и опоры.
- `MedievalVillageTerrain.h/.cpp`: адаптер Unreal для `USplineComponent`/PCG PolyLine, чтение Landscape и editor-only deformation в отдельном edit layer.
- `MedievalVillageTypes.h`: Blueprint-отражаемые enum. Числовые значения должны совпадать с `EFormat`, `EDistrictType`, `EArchitectureStyle`, `ELandscapeMode` и `EDeformationMode` в kernel.
- `MedievalVillageActor.h/.cpp`: публичные свойства, Blueprint API, настройка PCG instance, editor generation, spline delegates и bounds.
- `PCGMedievalVillageSettings.h/.cpp`: PCG settings/element; метаданные, выбор мешей/материалов, входы `Streets`/`Stream`/`Landscape` и преобразование координат в world space.
- `MedievalVillageParameters.h`: централизованные FName, пути ассетов и атрибутов.
- `MedievalVillageAssetBuilder.cpp`: создание `uasset` в проекте, графа и Blueprint; стандартный граф мигрируется аддитивно, существующие файлы не перезаписываются.
- `MedievalVillagePrimitiveBuilder.cpp`: куб, цилиндр и конус; архитектурные меши из переносимой геометрии, многослотовые материалы, UV, нормали, касательные и complex-as-simple collision.
- `MedievalVillageEditorModule.cpp`: отложенный автозапуск и консольная команда `Village.CreateAssets`.

## Самостоятельные тесты

В корне репозитория:

```bash
bash tests/run_tests.sh
# Альтернатива: CXX=clang++ bash tests/run_tests.sh
```

Требования: C++17-компилятор (`g++` по умолчанию), Python 3, Git. Скрипт собирает `tests/layout_tests.cpp` с `-Wall -Wextra -Wpedantic -Wshadow -Werror -O2`, запускает автономные тесты ядра, затем `tests/check_integration.py`. Временные бинарники удаляются; Python не требует сторонних пакетов. Статическая проверка также сравнивает 10 исходных PNG с `HEAD` и сверяет сигнатуры UE 5.8 `TBitArray::SetNum` и `UPCGGraphInputOutputSettings::AddPin` на заглушках.

Тесты ядра проверяют:

- 41 формат: индексы, дефолтные количества домов/районов, радиусы, этажи, ненулевой выход, конечные трансформы и положительный масштаб.
- Детерминированность: одинаковые входы дают одинаковые роли, трансформы, семена и районы; другой seed меняет seed точек и jitter.
- Исходную деревню: 8 домов, 2 дороги, центральная площадь, крыши, двери/окна, башня, колодец, 12 деревьев, props, Vein; стандартные дома имеют отдельные фасады/стены, фундамент, интерьер и оформление улиц.
- Сценарии `HouseCount = 0`, `bInclude* = false`, замена целых мешей, плотные города, нестандартные входы и `NaN`/`Infinity`.
- Водную инфраструктуру, рельсы, часовни, доки, террасы, district metadata и многоэтажность.
- Крупные города: 1–2 км, адаптивная плотность, стабильные ID, зазоры в стенах, отсутствие домов в каналах, переключатели, целые меши и совместимость со старыми пресетами.
- Редакторские сплайны: замкнутые пути, замена процедурных дорог/воды, мосты, смещения домов/деревьев, реальные размеры домов и метаданные.
- Landscape: `Snap`/`Conform`, нормали, сохранение Z/offset, разделение длинных сегментов, влияние площадок и индекс поиска; проверяется ядро, не UE-доступ к heightmap.
- Районы: собственные целые меши, варианты, этажи/крыши, восстановление частей после перемещения и историчная ориентация; отсутствие пересечений ориентированных домов во всех 41 форматах по умолчанию, регрессии для компактных пресетов и разных seed, а также сетка и доступные дуги Пристани.
- Архитектуру: 68 непустых мешей, 15 материалов, основной материал каждого меша, bounds, валидные/невырожденные грани, raycast-проверки дверей/окон/арок/лестничных отверстий; четыре стиля, переключатели интерьеров/улиц, мебель и балконы.
- Наполнение: детерминированные seed-варианты дворов и резервные позиции, монотонность/вложенность плотности, независимость переключателей, сохранение пользовательских мешей, дорожные/площадные/водные зазоры, равномерное распределение ограниченного бюджета по сплайнам и четырём квадрантам крупного города, болотные настилы и проекция дворов на Landscape.

Статическая интеграционная проверка сверяет:

- Порядок `EFormat` и отражённого enum; 122 параметров графа, 53 опциональных меша, 31 bool, 12 enum, 21 float, 4 int32 и 54 мягкие ссылки (включая Landscape). Отдельно проверяются 68 архитектурных ассетов и 15 материалов.
- Соответствие Actor → PCG settings, входы `Streets`/`Stream`/`Landscape`, именованные параметры/метаданные, Blueprint API, создание ассетов и неизменность PNG; подключение архитектуры, основные слоты материалов и fallback-палитра.

Эти проверки не заменяют Unreal Editor, UBT, компиляцию/загрузку Blueprint и визуальную проверку. В текущем окружении Unreal Editor и `.uproject` отсутствуют.

## Изменение плагина

1. Если добавляете формат, обновите `EFormat`, отражённый `EVillageSettlementFormat`, `DefaultHouses`, `DefaultRadius`, `DefaultDistricts`, `PlotFor`, инфраструктуру, тесты и [список форматов](FORMATS.md).
2. Если добавляете публичный параметр, обновите Actor, PCG settings, `MedievalVillageParameters.h`, `ConfigurePCG()` в Actor, `GetGraphParameters()` и defaults в asset builder. Добавьте getter/миграцию существующего стандартного графа через `IsUpgradeParameter`, `GraphHasRequiredParameters` и `UpgradeGraph`.
3. Если добавляете роль или меш, обновите `ERole`, `RoleName`, `ResolveMesh`, `ResolveMaterial`; для архитектурного ассета — `MedievalVillageGeometry.h`, `ArchitectureMeshFor`, `PrimaryMaterial`, editor builder и документацию. При необходимости обновите Actor/PCG.
4. Не меняйте исходные PNG; они не являются зависимостями плагина. `.gitignore` исключает UE-артефакты `Binaries`, `Intermediate`, `Saved` и `DerivedDataCache`.
5. После изменений запустите `bash tests/run_tests.sh`, затем [чек-лист в Unreal Editor](EDITOR_CHECKLIST.md).
