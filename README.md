# Medieval Village PCG — плагин для Unreal Engine 5.8

Плагин создаёт средневековые деревни, города и городки в Unreal Engine 5.8. В комплекте: Blueprint Actor, собственный PCG-узел, 41 формат (31 план HOE_U, 8 универсальных и 2 крупных города), редакторские сплайны улиц/ручья, привязка к Landscape, отдельная editor-only деформация, историчная планировка, районы и 53 заменяемых `StaticMesh`. Исходные PNG в репозитории не используются плагином и не изменяются.

## Быстрый старт

1. Скопируйте папку `Plugins/MedievalVillage` в `Plugins/` своего Unreal-проекта. Для проекта с Blueprint-контентом, но без C++-модуля, сначала добавьте C++-класс; см. [установку](docs/INSTALLATION.md).
2. Включите `Medieval Village PCG` в **Edit → Plugins**; встроенный плагин `PCG` должен быть включён. Отдельный плагин `StructUtils` не нужен: в UE 5.8 PropertyBag входит в `CoreUObject`. Перезапустите редактор.
3. После открытия редактора и загрузки уровня дождитесь автоматического создания ассетов. Если они не появились, выполните в консоли `Village.CreateAssets` и проверьте **Output Log**.
4. В Content Browser откройте `All → Content → MedievalVillage` (путь `/Game/MedievalVillage`) и перетащите `BP_MedievalVillage` на уровень.
5. В **Details → Village** выберите `Settlement Format`, `Seed`, количество домов; при необходимости нажмите **Generate Village**. Для замены примитивов используйте категории **Meshes**, **City Meshes** и **District Meshes**.
6. Для городов диаметром 1–2 км выберите `CityWaltConcentric` (крепость с кольцами и бастионами) или `CityPristanFan` (порт с веером каналов). Радиус `50000–100000` см даёт диаметр `1–2` км; по умолчанию `75000` см (1.5 км).
7. Для редакторских улиц и ручья добавьте точки в `StreetSpline`, `StreetSpline2`, `StreetSpline3` или `StreamSpline` и включите соответствующие переключатели. `LandscapeMode=Snap/Conform` проецирует объекты; деформация доступна отдельно кнопкой **Apply Landscape Deformation** в редакторе. Подробности: [параметры](docs/PARAMETERS.md).

> В репозитории нет `.uproject` или Unreal Editor. Плагин поставляется как исходный код, а ассеты `uasset` создаются в проекте-назначении при первом запуске редактора. UE-сборка и визуальная проверка должны выполняться в вашем проекте; см. [чек-лист](docs/EDITOR_CHECKLIST.md).

## Документация

[Индекс документации](docs/README.md).

- [Установка и перенос в другой проект](docs/INSTALLATION.md)
- [Параметры актёра, Blueprint API и PCG](docs/PARAMETERS.md)
- [Все 41 формат и их особенности](docs/FORMATS.md)
- [Крупные города 1–2 км: Валт и Пристань](docs/LARGE_CITIES.md)
- [Соответствие 31 плану HOE_U](docs/HOE_U.md)
- [Замена мешей, материалы и pivot](docs/MESHES.md)
- [Проверка в Unreal Editor и диагностика](docs/EDITOR_CHECKLIST.md)
- [Структура, разработка и самостоятельные тесты](docs/DEVELOPMENT.md)

## Автономная проверка

```bash
bash tests/run_tests.sh
```

Нужны C++17-компилятор (`g++` или `CXX=clang++`) и Python 3. Это проверяет ядро, соответствие параметров, метаданных и 10 исходных PNG; не заменяет компиляцию Unreal или визуальную проверку. Подробности: [разработка](docs/DEVELOPMENT.md).
