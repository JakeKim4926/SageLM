<#
SageLM 배포 묶음: Release|x64 검증 -> deploy\SageLM 에 실행 파일·양식·런타임 DLL 모으기 -> zip.
DB(data)는 넣지 않는다. 고객 PC 첫 실행 때 만들고 「엑셀 이관」으로 채운다.
#>
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$Root = Split-Path -Parent $PSScriptRoot
$OutDir = Join-Path $Root 'Release_x64'
$DeployRoot = Join-Path $Root 'deploy'
$Stage = Join-Path $DeployRoot 'SageLM'
$Templates = @('delivery_note.xls', 'statement.xls')
$CrtDlls = @('msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll')
$MfcDlls = @('mfc140u.dll')
$Toolset = 'VC145'

function Write-Step($Text) { Write-Host "`n=== $Text ===" -ForegroundColor Cyan }

Write-Step '검증 Release|x64'
& powershell -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'verify.ps1') -Configuration Release -Platform x64
if ($LASTEXITCODE -ne 0) { throw 'verify 실패 — 묶음을 만들지 않는다' }

Write-Step '런타임 DLL 찾기'
$VsWhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$VsPath = & $VsWhere -latest -products * -property installationPath
$RedistDir = Get-ChildItem -Directory (Join-Path $VsPath 'VC\Redist\MSVC') |
    Where-Object { (Test-Path (Join-Path $_.FullName "x64\Microsoft.$Toolset.CRT")) -and (Test-Path (Join-Path $_.FullName "x64\Microsoft.$Toolset.MFC")) } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
if (-not $RedistDir) { throw "Microsoft.$Toolset.CRT/MFC 재배포 폴더를 찾지 못했다" }
$CrtDir = Join-Path $RedistDir.FullName "x64\Microsoft.$Toolset.CRT"
$MfcDir = Join-Path $RedistDir.FullName "x64\Microsoft.$Toolset.MFC"
Write-Host "재배포 폴더: $($RedistDir.FullName)"

Write-Step '묶음 폴더 만들기'
if (Test-Path $Stage) { Remove-Item -Recurse -Force $Stage }
New-Item -ItemType Directory -Force (Join-Path $Stage 'templates') | Out-Null
Copy-Item (Join-Path $OutDir 'SageLM.exe') $Stage
foreach ($T in $Templates) {
    $Src = Join-Path $OutDir "templates\$T"
    if (-not (Test-Path $Src)) { throw "양식 파일 없음: $Src (저장소에 없는 파일이다. SageLM\templates 에 넣고 다시 빌드한다)" }
    Copy-Item $Src (Join-Path $Stage 'templates')
}
foreach ($D in $CrtDlls) { Copy-Item (Join-Path $CrtDir $D) $Stage }
foreach ($D in $MfcDlls) { Copy-Item (Join-Path $MfcDir $D) $Stage }

Write-Step 'zip'
$Zip = Join-Path $DeployRoot ("SageLM-{0}.zip" -f (Get-Date -Format 'yyyyMMdd'))
if (Test-Path $Zip) { Remove-Item -Force $Zip }
Compress-Archive -Path $Stage -DestinationPath $Zip
Get-ChildItem -Recurse $Stage | Where-Object { -not $_.PSIsContainer } |
    ForEach-Object { '{0,-40} {1,12:N0}' -f $_.FullName.Substring($Stage.Length + 1), $_.Length }
Write-Host "`n묶음: $Zip ($('{0:N0}' -f (Get-Item $Zip).Length) bytes)" -ForegroundColor Green
