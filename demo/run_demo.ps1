# Runs the full acceptance demo on Windows PowerShell: three runs = two restarts.
# Usage (from the repository folder):  powershell -ExecutionPolicy Bypass -File demo\run_demo.ps1
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")

$App = ".\build\workshop_app.exe"
if (-not (Test-Path $App)) { $App = ".\build\Debug\workshop_app.exe" }   # Visual Studio build
$Data = "demo\demo_data.txt"
$Students = "data\students.txt"
Remove-Item $Data, "$Data.tmp" -ErrorAction SilentlyContinue

Write-Host "===== Run 1 ====="
cmd /c "$App $Data $Students < demo\demo_part1.txt"
Write-Host ""; Write-Host "===== Run 2 (after restart) ====="
cmd /c "$App $Data $Students < demo\demo_part2.txt"
Write-Host ""; Write-Host "===== Run 3 (after restart) ====="
cmd /c "$App $Data $Students < demo\demo_part3.txt"
Write-Host ""; Write-Host "===== Final data file ====="
Get-Content $Data
