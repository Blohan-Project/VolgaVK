# AetherVK 0.6.2 · Winlator Vortek

- Android-сборка без X11/XCB, сохранена правка Gralloc для MT6897.
- Добавлена диагностика создания Vulkan-устройства и импорта AHardwareBuffer, упрощены структура пакета и метаданные.
- Отдельный патч `Winlator-11.3-SAF.patch` читает выбранный ZIP через Android ContentResolver. Патч предназначен для исходников Winlator 11.3; архив драйвера не изменяет установленный Winlator.
- Локальные проверки описаны в [оригинальной инструкции Астры](README-RU.md). В следующем сообщении тестер указал, что драйвер по-прежнему не импортируется. Рабочий импорт, Present и запуск ETS на телефоне не подтверждены.

[Готовый архив драйвера](https://chatgpt.com/library?file_id=libfile_fde3_f-a3a70cdd20e8819187ea83428b615a66_99f67d6c0f4081919123e26715bb0dea&account_id=personal) · [Оригинальный архив исходников](https://chatgpt.com/library?file_id=libfile_fde3_f-653449dbfb50819190621b705c072f38_99f67d6c0f4081919123e26715bb0dea&account_id=personal).
