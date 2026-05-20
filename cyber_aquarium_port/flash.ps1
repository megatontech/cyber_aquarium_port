# Cyber Aquarium 一键编译 + 刷写 + 启动检查
# 用法：右键“使用 PowerShell 运行”，或在 PowerShell 里执行 .\flash.ps1

$ErrorActionPreference = 'Continue'
Set-Location $PSScriptRoot

$Port  = if ($env:PORT) { $env:PORT } else { 'COM4' }
$Baud  = '921600'
$Build = '.pio\build\esp32dev'

Write-Host "==> 1) 编译 (esp32dev)" -ForegroundColor Cyan
py -3.13 -m platformio run --environment esp32dev
if ($LASTEXITCODE -ne 0) { Write-Host "编译失败，已停止。" -ForegroundColor Red; exit 1 }

$Bin = Join-Path $Build 'firmware.bin'
if (-not (Test-Path $Bin)) { Write-Host "找不到 $Bin" -ForegroundColor Red; exit 1 }

Write-Host "==> 2) 请让板子进入下载模式：" -ForegroundColor Yellow
Write-Host "    按住 BOOT -> 点一下 EN -> 松开 EN -> 继续按住 BOOT" -ForegroundColor Yellow
Write-Host "    （脚本 5 秒后开始刷写，期间保持 BOOT 按住）" -ForegroundColor Yellow
Start-Sleep -Seconds 5

Write-Host "==> 3) 刷写到 $Port" -ForegroundColor Cyan
$ok = $false
1..3 | ForEach-Object {
    if ($ok) { return }
    Write-Host "--- 第 $_ 次尝试 ---"
    py -3.13 -m esptool --chip esp32 --port $Port --baud $Baud `
        --before no-reset --after hard-reset write-flash -z 0x10000 $Bin
    if ($LASTEXITCODE -eq 0) { $ok = $true }
}
if (-not $ok) {
    Write-Host "刷写失败。请重新进下载模式后重跑本脚本。" -ForegroundColor Red
    exit 1
}
Write-Host "刷写成功 (Hash of data verified)" -ForegroundColor Green

Write-Host "==> 4) 读取启动日志 (6 秒)" -ForegroundColor Cyan
py -3.13 -c "import serial,time,sys; p='$Port';
s=serial.Serial(p,115200,timeout=0.2); t0=time.time(); buf=b''
while time.time()-t0<6:
    d=s.read(256)
    if d: buf+=d
s.close(); print(buf.decode('utf-8','replace')[-1500:])"
