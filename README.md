# Medieval Village PCG — плагин для Unreal Engine 5.8

Плагин создаёт средневековые деревни, города и городки в Unreal Engine 5.8. В комплекте: Blueprint Actor, собственный PCG-узел, 39 форматов (31 план HOE_U + 8 универсальных), заменяемые `StaticMesh`, инфраструктурные генераторы и процедурные fallback-примитивы. Исходные PNG в репозитории не используются плагином и не изменяются.

## Быстрый старт

1. Скопируйте папку `Plugins/MedievalVillage` в `Plugins/` своего Unreal-проекта. Для проекта с Blueprint-контентом, но без C++-модуля, сначала добавьте C++-класс; см. [установку](docs/INSTALLATION.md).
2. Включите `Medieval Village PCG` в **Edit → Plugins**; встроенные зависимости `PCG` и `StructUtils` должны быть включены. Перезапустите редактор.
3. После открытия редактора и загрузки уровня дождитесь автоматического создания ассетов. Если они не появились, выполните в консоли `Village.CreateAssets` и проверьте **Output Log**.
4. В Content Browser откройте `All → Content → MedievalVillage` (путь `/Game/MedievalVillage`) и перетащите `BP_MedievalVillage` на уровень.
5. В **Details → Village** выберите `Settlement Format`, `Seed`, количество домов; при необходимости нажмите **Generate Village**. Для замены примитивов используйте категории **Meshes** и **City Meshes**.

> В репозитории нет `.uproject` или Unreal Editor. Плагин поставляется как исходный код, а ассеты `uasset` создаются в проекте-назначении при первом запуске редактора. UE-сборка и визуальная проверка должны выполняться в вашем проекте; см. [чек-лист](docs/EDITOR_CHECKLIST.md).

## Документация

[Индекс документации](docs/README.md).

- [Установка и перенос в другой проект](docs/INSTALLATION.md)
- [Параметры актёра, Blueprint API и PCG](docs/PARAMETERS.md)
- [Все 39 форматов и их особенности](docs/FORMATS.md)
- [Соответствие 31 плану HOE_U](docs/HOE_U.md)
- [Замена мешей, материалы и pivot](docs/MESHES.md)
- [Проверка в Unreal Editor и диагностика](docs/EDITOR_CHECKLIST.md)
- [Структура, разработка и самостоятельные тесты](docs/DEVELOPMENT.md)

## Автономная проверка

```bash
bash tests/run_tests.sh
```

Нужны C++17-компилятор (`g++` или `CXX=clang++`) и Python 3. Это проверяет ядро, соответствие параметров, метаданных и 10 исходных PNG; не заменяет компиляцию Unreal или визуальную проверку. Подробности: [разработка](docs/DEVELOPMENT.md).
