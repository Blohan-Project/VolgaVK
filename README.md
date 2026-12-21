# AetherVK

Экспериментальная сборка Vulkan для Android ARM64 на основе [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk/commit/f43437501d8cd8c0733327adaf87d818d86ce64b). Профили разработаны для Mali-G615 MC6 и G720 MC8.

[Сборка](BUILD.md) · [Тест Winlator](smoke/README-RU.txt) · [Лицензии](mali-panvk-main/THIRD_PARTY_NOTICES.md)

| Тег | Содержание |
| --- | --- |
| v0.1 | Android HAL, диагностическое приложение, профиль G720 |
| v0.3 | G615, режимы ожидания, сравнение вычислений и изображения |
| v0.4 | Варианты Android, GameHub, X11 и Wayland, тест Direct3D 11 |

Теги восстановлены из архивов исходников. Даты коммитов соответствуют импорту. На MT6897 в версии 0.3 вычисления и тестовый кадр прошли проверку, штатный драйвер оказался быстрее. Запуск игры в Winlator на 0.4 ещё не подтверждён.

Для проверки профилей запусти `bash check.sh`. Для отчёта о сбое укажи модель GPU, версию Android, форк эмулятора, драйвер, DXVK и последний успешный шаг теста. Удали личные данные из логов.

## Обновления Астры

[Probe 0.9.0](astra/probe-0.9.0/README.md) · [AetherVK 0.7.1 EXP и Probe 0.8.1](astra/0.7.1-exp/README.md) · [0.7.0 EXP](astra/0.7.0-exp/README.md) · [История версий](CHANGELOG.md) · [Архив исходников](astra/README.md).
