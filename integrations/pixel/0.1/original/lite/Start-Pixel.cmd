@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0"
set "PATH=%PATH%;%~dp0platform-tools"
where adb.exe >nul 2>&1 || goto noadb
adb.exe get-state | findstr /x "device" >nul || goto noadb
set "pkg=com.volgavk.testx"
set "apk=VolgaVK-Pixel-01.apk"
set "base=Winlator_Mali_1.2.1_Bionic_Standard.apk"
set "out=Pixel-%RANDOM%-%RANDOM%.txt"
if exist "%apk%" goto verify
if exist "%base%" goto build
if not exist Pixel.bin goto fail
set "src="
for /f "tokens=2 delims=:" %%G in ('adb.exe shell pm path com.winlator.mali ^| findstr /L /C:"/base.apk"') do set "src=%%G"
if not defined src goto fail
echo Reading Winlator Mali 1.2.1 from the phone...
adb.exe pull "%src%" "%base%" || goto fail
:build
echo Reconstructing signed APK...
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop';Add-Type -AssemblyName System.IO.Compression.FileSystem;if((Get-FileHash -LiteralPath $env:base -Algorithm SHA256).Hash -ne '7aea25dc144dc97a00e6b33b77fb9ce107a2841befd535d90343ce2ca8dab97f'){throw 'Wrong base APK'};$z=[IO.Compression.ZipFile]::OpenRead($env:base);$f=[IO.BinaryReader]::new([IO.File]::OpenRead('Pixel.bin'));$o=[IO.File]::Create($env:apk+'.part');try{while($f.BaseStream.Position -lt $f.BaseStream.Length){$n=$f.ReadInt32();$k=$f.ReadInt32();$o.Write($f.ReadBytes($n),0,$n);if($k -gt 0){$name=[Text.Encoding]::UTF8.GetString($f.ReadBytes($k));$s=$z.GetEntry($name).Open();$s.CopyTo($o);$s.Dispose()}}}finally{$o.Dispose();$z.Dispose();$f.Dispose()}"
if errorlevel 1 goto fail
move /y "%apk%.part" "%apk%" >nul || goto fail
:verify
powershell.exe -NoProfile -Command "if((Get-FileHash -LiteralPath $env:apk -Algorithm SHA256 -ErrorAction Stop).Hash -ne '4eeff20e9b2e3fb965d926d0e763a7423b6c30378aa585403201047246f7fc7d'){exit 1}" || goto fail
adb.exe install -r "%apk%" || goto fail
echo Pixel test >"%out%"
adb.exe shell getprop ro.product.device >>"%out%"
adb.exe shell getprop ro.build.fingerprint >>"%out%"
adb.exe shell getconf PAGE_SIZE >>"%out%"
adb.exe shell am start -n %pkg%/com.winlator.cmod.MainActivity >>"%out%" 2>&1
echo Start a game. After success, a crash or a hang, press any key to collect diagnostics.
pause
adb.exe shell ps -A | findstr /i "volgavk wine box64 fexserver services.exe explorer.exe dxvk" >>"%out%"
adb.exe logcat -d -b main -b system -b crash -v threadtime -t 9000 | findstr /i "VolgaPixel VolgaVK com.volgavk.testx libwinlator libvolga072 libvolgapixel libvulkan_wrapper GraphicsDriverExtraction XServerDisplayActivity GuestProgramLauncherComponent wine64 wineserver DXVK Box64 FEXCore" >>"%out%"
adb.exe shell dumpsys activity exit-info %pkg% >>"%out%" 2>&1
echo Review before sharing %out%
notepad.exe "%out%"
exit /b 0
:noadb
echo Connect one authorized phone and make adb.exe available in PATH or this folder.
pause
exit /b 1
:fail
echo Failed. Use the complete VolgaVK-Pixel-01.apk if the original Standard 1.2.1 is missing or different.
pause
exit /b 1
