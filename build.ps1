# Builds the firmware:  powershell -ExecutionPolicy Bypass -File build.ps1
# Needs arm-none-eabi-gcc: in ..\arm-gcc, in the PATH or given with -Gcc <bin directory>
param([string]$Gcc = "")

$ErrorActionPreference = "Stop"
$src = Join-Path $PSScriptRoot "stm32f4_src"
$out = Join-Path $PSScriptRoot "build"

if (-not $Gcc) {
	$local = Get-ChildItem (Join-Path $PSScriptRoot "..\arm-gcc\*\bin\arm-none-eabi-gcc.exe") -ErrorAction SilentlyContinue | Select-Object -Last 1
	if ($local) { $Gcc = $local.DirectoryName }
	else { $Gcc = Split-Path (Get-Command arm-none-eabi-gcc).Source }
}
$cc = Join-Path $Gcc "arm-none-eabi-gcc"

if (Test-Path $out) { Remove-Item -Recurse -Force $out }
New-Item -ItemType Directory $out | Out-Null

$cpu = "-mcpu=cortex-m4", "-mthumb", "-mfloat-abi=soft"
$inc = "cmsis", "cmsis_boot", "cmsis_lib\include", "lib", "lib\usb_lolevel", "src" | ForEach-Object { "-I" + (Join-Path $src $_) }
$flags = $cpu + $inc + @("-std=gnu11", "-O2", "-g", "-ffunction-sections", "-fdata-sections", "-fno-strict-aliasing", "-DUSE_STDPERIPH_DRIVER")

# syscalls\syscalls.c is not used, the library has its own stubs
$files = Get-ChildItem -Recurse -Filter *.c (Join-Path $src "cmsis_boot"), (Join-Path $src "cmsis_lib"), (Join-Path $src "lib"), (Join-Path $src "src")
$objects = @()
foreach ($f in $files) {
	$o = Join-Path $out ($f.BaseName + ".o")
	# all warnings for our own code only, not for the ST libraries
	$warn = @("-Wall")
	if ($f.DirectoryName -eq (Join-Path $src "src")) { $warn += "-Wextra" }
	& $cc @flags @warn -c $f.FullName -o $o
	if ($LASTEXITCODE) { throw "Error in $($f.Name)" }
	$objects += $o
}

$elf = Join-Path $out "PIN2RPI.elf"
& $cc @cpu -nostartfiles "--specs=nano.specs" "--specs=nosys.specs" "-Wl,--gc-sections" "-Wl,-Map=$out\PIN2RPI.map" -T (Join-Path $src "stm32f407vg.ld") @objects -o $elf
if ($LASTEXITCODE) { throw "Linker error" }
& (Join-Path $Gcc "arm-none-eabi-objcopy") -O binary $elf (Join-Path $out "PIN2RPI.bin")
& (Join-Path $Gcc "arm-none-eabi-objcopy") -O ihex $elf (Join-Path $out "PIN2RPI.hex")
& (Join-Path $Gcc "arm-none-eabi-size") $elf
Get-ChildItem $out -Filter PIN2RPI.* | Select-Object Name, Length
