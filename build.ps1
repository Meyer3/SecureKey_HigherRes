# =============================================================
#  build.ps1  -  SecureKey: self-contained build (Windows)
#
#  Everything lives in .\.arduino inside this project folder:
#  arduino-cli, ESP32 core, libraries, build output. Nothing is
#  installed system-wide and no other Arduino setup is touched.
#
#  Recipe = .github/workflows/build.yml (pinned versions):
#    arduino-cli 0.35.3, esp32 core 2.0.16, NimBLE-Arduino 1.4.3,
#    Adafruit NeoPixel, Makerfabs Arduino_GFX 1.3.7 fork (SH8601),
#    T-vK ESP32-BLE-Keyboard (patched: NimBLE + Just-Works pairing).
#  The last two are NOT downloaded by this script and not part of the git
#  repo: on a fresh clone, put them into .arduino\user\libraries first
#  (sources and patches: see .github/workflows/build.yml).
#
#  Usage:  VS Code -> Terminal -> Run Build Task (Ctrl+Shift+B)
#     or:  powershell -ExecutionPolicy Bypass -File build.ps1
# =============================================================
param([switch]$Upload, [string]$Port)
$ErrorActionPreference = "Stop"
$drv = $null
$ProgressPreference    = "SilentlyContinue"   # much faster Invoke-WebRequest

$root   = $PSScriptRoot
$ad     = Join-Path $root ".arduino"
$bin    = Join-Path $ad "bin"
$cli    = Join-Path $bin "arduino-cli.exe"
$cfg    = Join-Path $ad "arduino-cli.yaml"
$out    = Join-Path $root "build"
$sketch = Join-Path $root "06_PasswordManager"
$fqbn   = "esp32:esp32:esp32s3:PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,FlashSize=16M,USBMode=default,CDCOnBoot=cdc"

New-Item -ItemType Directory -Force -Path $bin, $out | Out-Null
$clilog = Join-Path $out "arduino-cli.log"
if (Test-Path $clilog) { Remove-Item $clilog }
Start-Transcript -Path (Join-Path $out "build.log") -Force | Out-Null

function Step($msg) { Write-Host "`n==> $msg" -ForegroundColor Cyan }
function Invoke-Acli {
    # Native output -> console AND build\arduino-cli.log (stderr included)
    $old = $ErrorActionPreference; $ErrorActionPreference = "Continue"
    & $cli --config-file $cfg @args 2>&1 | ForEach-Object { "$_" } | Tee-Object -FilePath $clilog -Append
    $code = $LASTEXITCODE; $ErrorActionPreference = $old
    if ($code -ne 0) { throw "arduino-cli $($args -join ' ') failed ($code) - see build\arduino-cli.log" }
}

try {
    # 1. arduino-cli 0.35.3 (v1.x rejects esp32@2.0.16 FQBN options)
    if (-not (Test-Path $cli)) {
        Step "Downloading arduino-cli 0.35.3"
        $zip = Join-Path $ad "arduino-cli.zip"
        Invoke-WebRequest -UseBasicParsing -OutFile $zip `
            "https://github.com/arduino/arduino-cli/releases/download/v0.35.3/arduino-cli_0.35.3_Windows_64bit.zip"
        Expand-Archive -Force $zip $bin
        Remove-Item $zip
    }

    # 2. Project-local config. The esp32 2.0.16 gcc builds very long internal
    #    paths (Windows MAX_PATH = 260) -> mount .arduino as a temporary
    #    drive letter so the toolchain sees short paths. Files stay in .arduino.
    foreach ($l in "Z","Y","X","W","V","U","T","S","R","Q") {
        if (-not (Test-Path "${l}:\")) { $drv = "${l}:"; break }
    }
    if (-not $drv) { throw "No free drive letter for subst" }
    subst $drv $ad
    if ($LASTEXITCODE -ne 0) { throw "subst $drv failed" }
    Write-Host "    (.arduino mounted as $drv for short paths)"
    $p = $drv
@"
board_manager:
  additional_urls:
    - https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
directories:
  data: "$p/data"
  downloads: "$p/staging"
  user: "$p/user"
library:
  enable_unsafe_install: true
"@ | Set-Content -Encoding ASCII $cfg

    # 3. ESP32 core 2.0.16 (NOT 3.x - breaks the GFX fork)
    $installed = (& $cli --config-file $cfg core list) -join "`n"
    if ($installed -notmatch "esp32:esp32\s+2\.0\.16") {
        Step "Installing ESP32 core 2.0.16 (one-time, several hundred MB)"
        Invoke-Acli core update-index
        Invoke-Acli core install "esp32:esp32@2.0.16"
    }

    # 4. Library-Manager libraries (pinned)
    $libs = (& $cli --config-file $cfg lib list) -join "`n"
    if ($libs -notmatch "NimBLE-Arduino\s+1\.4\.3" -or $libs -notmatch "Adafruit_NeoPixel|Adafruit NeoPixel") {
        Step "Installing NimBLE-Arduino 1.4.3 + Adafruit NeoPixel"
        Invoke-Acli lib update-index
        Invoke-Acli lib install "NimBLE-Arduino@1.4.3"
        Invoke-Acli lib install "Adafruit NeoPixel"
    }

    # 5. Compile
    Step "Compiling 06_PasswordManager"
    Invoke-Acli compile --fqbn $fqbn `
        --build-path "$drv\build-cache" `
        --output-dir $out `
        $sketch

    Write-Host "`nBUILD OK  ->  $out" -ForegroundColor Green
    Get-ChildItem $out -Filter *.bin | Format-Table Name, Length -AutoSize

    # 6. Optional upload (-Upload [-Port COMx])
    if ($Upload) {
        # All ESP32-S3 serial ports (Espressif USB VID 0x303A)
        function Get-EspPort {
            $list = (& $cli --config-file $cfg board list --format json) -join "`n" | ConvertFrom-Json
            $ports = @($list | ForEach-Object { if ($_.detected_ports) { $_.detected_ports } else { $_ } })
            @($ports | Where-Object { $_.port.protocol -eq "serial" -and $_.port.properties.vid -match "303A" } |
                ForEach-Object { $_.port.address })
        }
        # ROM bootloader / USB-Serial-JTAG = PID 1001, SecureKey firmware = another PID
        function Test-Bootloader([string]$name) {
            [bool](Get-CimInstance Win32_PnPEntity -Filter "Name LIKE '%($name)%'" |
                Where-Object { $_.DeviceID -match "VID_303A&PID_1001" })
        }
        if (-not $Port) {
            Step "Detecting board"
            $esp = @(Get-EspPort)
            if ($esp.Count -eq 0) { throw "No ESP32-S3 found. Plug in via USB-C, or hold BOOT + tap RST, or pass -Port COMx" }
            if ($esp.Count -gt 1) { throw "Several ESP32 ports found ($($esp -join ', ')) - pass -Port COMx" }
            $Port = $esp[0]
        }

        # The running firmware owns the USB port (TinyUSB). Opening it at 1200 baud
        # and dropping DTR asks it to reboot into the ROM bootloader, which shows
        # up again shortly after, usually as a different COM port.
        if (Test-Bootloader $Port) { Step "$Port is already in the bootloader" }
        else {
        Step "Asking $Port to enter the bootloader (1200 baud touch)"
        $others = @(Get-EspPort | Where-Object { $_ -ne $Port })
        try {
            $sp = New-Object System.IO.Ports.SerialPort $Port, 1200
            $sp.DtrEnable = $true; $sp.Open(); Start-Sleep -Milliseconds 200
            $sp.DtrEnable = $false; Start-Sleep -Milliseconds 100; $sp.Close()
        } catch { Write-Host "    ($($_.Exception.Message))" }
        Start-Sleep -Seconds 3
        for ($i = 0; $i -lt 10; $i++) {
            $new = @(Get-EspPort | Where-Object { $others -notcontains $_ })
            if ($new.Count -eq 1) { $Port = $new[0]; break }
            Start-Sleep -Seconds 1
        }
        }

        # --no-stub: esptool's RAM stub loses the native USB link on this board
        # ("No serial data received"); the ROM loader is slower but reliable.
        # Same 4 images/offsets as the Arduino recipe; NVS and FFat are not touched.
        Step "Uploading to $Port (about 2 minutes)"
        $esptool = (Get-ChildItem "$drv\data\packages\esp32\tools\esptool_py" -Recurse -Filter esptool.exe | Select-Object -First 1).FullName
        $boot0   = "$drv\data\packages\esp32\hardware\esp32\2.0.16\tools\partitions\boot_app0.bin"
        $n       = Join-Path $out "06_PasswordManager.ino"
        $old = $ErrorActionPreference; $ErrorActionPreference = "Continue"
        & $esptool --chip esp32s3 --port $Port --baud 115200 --before default_reset --after no_reset --no-stub `
            write_flash --flash_mode keep --flash_freq keep --flash_size keep `
            0x0 "$n.bootloader.bin" 0x8000 "$n.partitions.bin" 0xe000 $boot0 0x10000 "$n.bin" `
            2>&1 | ForEach-Object { "$_" } | Tee-Object -FilePath $clilog -Append
        $code = $LASTEXITCODE
        if ($code -eq 0) {
            # The 1200 baud touch sets a "force download boot" flag that survives a
            # reset, so the chip would stay in the bootloader (display keeps showing
            # its last frame). Clear RTC_CNTL_OPTION1_REG bit 0, then reset.
            Step "Starting the new firmware"
            & $esptool --chip esp32s3 --port $Port --baud 115200 --before no_reset --after hard_reset --no-stub `
                write_mem 0x6000812C 0 0x1 2>&1 | ForEach-Object { "$_" } | Tee-Object -FilePath $clilog -Append
        }
        $ErrorActionPreference = $old
        if ($code -ne 0) { throw "esptool failed ($code). Hold BOOT, tap RST, release BOOT, then run again." }
        Write-Host "`nUPLOAD OK  ->  $Port" -ForegroundColor Green
        $running = $false
        for ($i = 0; $i -lt 10 -and -not $running; $i++) {
            Start-Sleep -Seconds 1
            $running = [bool](@(Get-EspPort | Where-Object { -not (Test-Bootloader $_) }).Count)
        }
        if ($running) { Write-Host "FIRMWARE RUNNING" -ForegroundColor Green }
        else { Write-Host "BOARD NOT RESTARTED - tap RST once." -ForegroundColor Yellow }
    }
}
catch {
    Write-Host "`nBUILD FAILED: $_" -ForegroundColor Red
    exit 1
}
finally {
    if ($drv) { subst $drv /D | Out-Null }
    Stop-Transcript | Out-Null
}
