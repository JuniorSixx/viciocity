# Vicio City - compila a DLL e o painel e coloca tudo em .\bin
# Uso:  .\build.ps1                      (usa o zig que estiver no PATH)
#       .\build.ps1 -Zig C:\zig\zig.exe  (caminho do zig.exe)
param([string]$Zig = "zig")

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$bin  = Join-Path $root "bin"
New-Item -ItemType Directory -Force $bin | Out-Null

if (-not (Get-Command $Zig -ErrorAction SilentlyContinue)) {
  throw "Zig nao encontrado. Baixe em https://ziglang.org/download/ e rode .\build.ps1 -Zig <caminho do zig.exe>"
}

Write-Host "[1/2] trainervi_v2.dll"
& $Zig cc -target x86_64-windows-gnu -shared -O2 -o (Join-Path $bin "trainervi_v2.dll") (Join-Path $root "src\dll\trainervi.c") -lkernel32 -luser32
if ($LASTEXITCODE -ne 0) { throw "falha ao compilar a DLL" }
Remove-Item (Join-Path $bin "trainervi_v2.pdb"), (Join-Path $bin "trainervi_v2.lib"), (Join-Path $bin "trainervi.lib") -ErrorAction SilentlyContinue

Write-Host "[2/2] VicioCity.exe"
$csc = Join-Path $env:WINDIR "Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if (-not (Test-Path $csc)) { throw "csc.exe do .NET Framework 4 nao encontrado" }
$app = Join-Path $root "src\app"
$exe = Join-Path $bin "VicioCity.exe"
Push-Location $app
try {
  & $csc /nologo /codepage:65001 /target:winexe /optimize /nowarn:169,649 `
    /win32icon:VicioCity.ico /resource:VicioCity.ico,VicioCity.ico `
    "/out:$exe" `
    /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:System.Core.dll VicioCity.cs
  if ($LASTEXITCODE -ne 0) { throw "falha ao compilar o painel" }
} finally { Pop-Location }

Write-Host "Pronto: $bin"
