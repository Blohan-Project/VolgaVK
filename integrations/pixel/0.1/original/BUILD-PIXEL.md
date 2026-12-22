# VolgaVK Pixel 01
Тестовая модификация Winlator Mali (GunaCharanTeja, BrunoSX и участники). База и исходники
https://github.com/GunaCharanTeja/WinlatorMali/tree/bionic-mali-1.2.1
https://github.com/GunaCharanTeja/WinlatorMali/releases/download/bionic-mali-1.2.1/Winlator_Mali_1.2.1_Bionic_Standard.apk

В наборе исходники изменённого нативного компонента work/cpp, адаптер и упаковщик. Java/Dex остаются от оригинального APK. VolgaVK 072A и Wrapper — готовые бинарные компоненты. setup.py описывает изменения исходного дерева cpp, повторно запускать его поверх work/cpp не нужно. Настройки используют системный Vulkan. Внешняя загрузка Adrenotools отключена. Для игры Wrapper-v2 использует копию стандартного Wrapper с прямым вызовом адаптера. LD_LIBRARY_PATH гостя должен включать usr/lib. Внешние обновления графических компонентов не проверены.
 
Linux x64, JDK 21, CMake 3.31, Ninja, Python 3 с zstandard, распакованные android-ndk-r27c и Android Build Tools 35 (android-15). Сохранить оригинальный Standard как orig.apk. В пустом рабочем каталоге с файлами комплекта выполнить

    bash native.sh
    bash bridge.sh
    python pack.py
    export PASS="$(openssl rand -hex 24)"
    bash sign.sh
    python delta.py

Сохранить свой пароль и ключ pixel.jks отдельно. Для нового ключа заменить SHA-256 APK в lite/Start-Pixel.cmd значением из hash. Приватный ключ тестовой сборки не включён. Скрипт delta.py также проверяет восстановление APK. Необходимые для расшифровки стека адреса нативного кода сохранены в native/libwinlator.so (до strip).
