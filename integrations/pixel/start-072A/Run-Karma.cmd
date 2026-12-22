@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0"
set "PATH=%PATH%;%~dp0platform-tools"
where adb.exe >nul 2>&1 || goto noadb
adb.exe get-state | findstr /x "device" >nul || goto noadb
set "pkg=com.winlator.mali"
set "apk=Winlator_Mali_1.2.1_Bionic_Standard.apk"
set "url=https://github.com/GunaCharanTeja/WinlatorMali/releases/download/bionic-mali-1.2.1/%apk%"
set "drv=VolgaVK072A.zip"
set "report=Karma-%RANDOM%-%RANDOM%"
mkdir "%report%" || goto fail
adb.exe shell getprop ro.product.device >"%report%\device.txt"
adb.exe shell getprop ro.build.fingerprint >>"%report%\device.txt"
adb.exe shell getconf PAGE_SIZE >>"%report%\device.txt" 2>&1
type "%report%\device.txt"
powershell.exe -NoProfile -Command "if ((Get-FileHash -LiteralPath $env:drv -Algorithm SHA256 -ErrorAction Stop).Hash -ne '5d951d4a68da0237c4f253eee497d189fbdd98f848a3938e35c2697012ff6844'){exit 1}" || goto fail
adb.exe shell pm path %pkg% | findstr /b "package:" >nul && goto ready
echo Install Winlator Mali Standard alongside Winlator. No app is removed.
echo The APK download from GitHub is 445 MB. Press Ctrl+C to cancel.
pause
if exist "%apk%" goto verify
curl.exe -fL --retry 2 -o "%apk%.part" "%url%" || goto fail
move /y "%apk%.part" "%apk%" >nul || goto fail
:verify
powershell.exe -NoProfile -Command "if ((Get-FileHash -LiteralPath $env:apk -Algorithm SHA256 -ErrorAction Stop).Hash -ne '7aea25dc144dc97a00e6b33b77fb9ce107a2841befd535d90343ce2ca8dab97f'){exit 1}" || goto fail
adb.exe install "%apk%" || goto fail
:ready
adb.exe shell dumpsys package %pkg% | findstr /i "versionName versionCode" >>"%report%\device.txt"
adb.exe shell mkdir -p /sdcard/Download/%report% || goto fail
adb.exe push "%drv%" /sdcard/Download/%report%/ || goto fail
echo Driver in Download/%report%/
set "ts="
for /f "tokens=1" %%T in ('adb.exe shell date +%%s') do set "ts=%%T"
adb.exe shell am start -n %pkg%/com.winlator.cmod.MainActivity >"%report%\start.txt" 2>&1
type "%report%\start.txt"
echo See START.txt. After launching the game, a crash or 60s of hanging, press any key here.
pause
adb.exe shell ps -A >"%report%\processes-local.txt" 2>&1
adb.exe logcat -d -b main -b system -b crash -v threadtime -t 6000 >"%report%\log-local.txt" 2>&1
if not defined ts goto summary
adb.exe logcat -d -b main -b system -b crash -v threadtime -T "%ts%.000" >"%report%\session-local.txt" 2>&1
:summary
set "out=%report%\report.txt"
echo VolgaVK Pixel - local diagnostic report >"%out%"
type "%report%\device.txt" >>"%out%"
type "%report%\start.txt" >>"%out%"
echo Processes >>"%out%"
findstr /i "winlator wine box64 wow64 fexserver wineserver services.exe explorer.exe dxvk" "%report%\processes-local.txt" >>"%out%"
echo Relevant logs >>"%out%"
for %%L in ("%report%\session-local.txt" "%report%\log-local.txt") do if exist %%L findstr /i "VolgaVK PanVK winlator Adrenotools GraphicsDriverExtraction box64 wine64 wineserver FEXCore DXVK libvulkan_panfrost libwinlator linker64 SIGILL SIGSEGV" %%L >>"%out%"
echo Review before sharing: %out%
echo Keep the other local logs private.
notepad.exe "%out%"
exit /b 0
:noadb
echo Connect ONE phone, allow USB debugging and place adb.exe with its DLLs in this folder or PATH.
pause
exit /b 1
:fail
echo Failed. Check the error above, disk space and APK hashes. No automatic uninstall.
pause
exit /b 1
