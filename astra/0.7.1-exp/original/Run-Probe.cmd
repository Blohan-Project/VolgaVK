@echo off
setlocal
cd /d "%~dp0"
where adb.exe >nul 2>&1 || goto missing
adb.exe get-state || goto fail
adb.exe install -r "AetherVK-Probe-081.apk" || goto fail
set "run=%RANDOM%-%RANDOM%"
set "report=Probe-%run%.txt"
echo AetherVK Probe 0.8.1 >"%report%"
call :test stock
call :test custom
type "%report%"
echo Send %report% to the tester group.
pause
exit /b
:test
set "marker=ProbeStart-%run%-%1"
adb.exe shell log -t AetherProbe %marker% || goto :eof
adb.exe shell am start -S -n org.blohan.vkprobe/.Main --es mode %1
for /l %%i in (1,1,30) do (
 timeout /t 1 /nobreak >nul
 adb.exe logcat -d -v brief -s AetherProbe:I | powershell.exe -NoProfile -Command "$input | ForEach-Object {if($_.Contains('%marker%')){$show=$true};if($show){$_}}" >"part-%run%.tmp"
 findstr /C:" END" "part-%run%.tmp" >nul && goto done
)
echo %1 did not finish within the time limit >>"%report%"
adb.exe logcat -b crash -d | findstr /I /C:"org.blohan.vkprobe" /C:"libvulkan_panfrost" /C:"libprobe.so" >>"%report%"
:done
type "part-%run%.tmp" >>"%report%"
del "part-%run%.tmp"
exit /b
:missing
echo Put the APK and this CMD next to adb.exe or add platform-tools to PATH.
:fail
echo Check USB debugging, authorization and the APK file.
pause
exit /b 1
