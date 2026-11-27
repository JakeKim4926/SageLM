<#
SageLM 검증 루프: 빌드 -> 신규 파일 등록 검사 -> 단위 테스트.
하나라도 실패하면 exit 1. 사용법은 CLAUDE.md 「검증」 참조.
#>
param(
    [ValidateSet('Debug', 'Release')] [string] $Configuration = 'Debug',
    [ValidateSet('x64', 'Win32')] [string] $Platform = 'x64',
    [switch] $SkipBuild
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$Root = Split-Path -Parent $PSScriptRoot
$Failed = @()

function Write-Step($Text) { Write-Host "`n=== $Text ===" -ForegroundColor Cyan }

$VsWhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $VsWhere)) { throw "vswhere.exe 없음: Visual Studio 설치를 확인한다" }
$VsPath = & $VsWhere -latest -products * -requires Microsoft.Component.MSBuild -property installationPath
if (-not $VsPath) { throw "MSBuild가 있는 Visual Studio를 찾지 못했다" }
$MSBuild = Join-Path $VsPath 'MSBuild\Current\Bin\MSBuild.exe'
$VSTest = Join-Path $VsPath 'Common7\IDE\Extensions\TestPlatform\vstest.console.exe'

# 1. 빌드 --------------------------------------------------------------------
if (-not $SkipBuild) {
    Write-Step "빌드 $Configuration|$Platform"
    $SlnPlatform = if ($Platform -eq 'Win32') { 'x86' } else { 'x64' }
    & $MSBuild (Join-Path $Root 'SageLM.slnx') "/p:Configuration=$Configuration" "/p:Platform=$SlnPlatform" /m /nologo /v:minimal
    if ($LASTEXITCODE -ne 0) { $Failed += '빌드' }
}

# 2. 신규 파일 등록 검사 (coding-design 「신규 파일 추가 절차」) ---------------
Write-Step '신규 파일 등록 검사 (vcxproj / filters)'
function Get-ProjectItems($File) {
    $Xml = [xml](Get-Content -LiteralPath $File -Raw -Encoding UTF8)
    $Ns = @{ m = 'http://schemas.microsoft.com/developer/msbuild/2003' }
    Select-Xml -Xml $Xml -Namespace $Ns -XPath '//m:ClCompile[@Include] | //m:ClInclude[@Include]' |
        ForEach-Object { $_.Node.Include.ToLowerInvariant() }
}
$Projects = @(
    @{ Dir = 'SageLM';       Name = 'SageLM';       Scan = @('app') },
    @{ Dir = 'SageLM.Tests'; Name = 'SageLM.Tests'; Scan = @('.') }
)
foreach ($P in $Projects) {
    $ProjDir = Join-Path $Root $P.Dir
    $InProj = Get-ProjectItems (Join-Path $ProjDir "$($P.Name).vcxproj")
    $InFilters = Get-ProjectItems (Join-Path $ProjDir "$($P.Name).vcxproj.filters")
    foreach ($ScanDir in $P.Scan) {
        $Base = (Resolve-Path (Join-Path $ProjDir $ScanDir)).Path
        Get-ChildItem -LiteralPath $Base -Recurse -File |
            Where-Object { $_.Extension -in '.cpp', '.h' -and $_.FullName -notmatch '\\(Debug|Release|Intermediate|x64)[^\\]*\\' } |
            ForEach-Object {
                $Rel = $_.FullName.Substring($ProjDir.Length + 1).ToLowerInvariant()
                if ($InProj -notcontains $Rel) { $Failed += "vcxproj 누락: $($P.Dir)\$Rel" }
                if ($InFilters -notcontains $Rel) { $Failed += "filters 누락: $($P.Dir)\$Rel" }
            }
    }
    $Missing = $InProj | Where-Object { $InFilters -notcontains $_ }
    foreach ($M in $Missing) { $Failed += "filters 누락: $($P.Dir)\$M" }
}
if (-not ($Failed | Where-Object { $_ -like '*누락*' })) { Write-Host '등록 누락 없음' }

# 3. 단위 테스트 --------------------------------------------------------------
Write-Step '단위 테스트'
$Plat = if ($Platform -eq 'Win32') { 'x32' } else { 'x64' }
$TestDll = Join-Path $Root "$($Configuration)_$Plat\Tests\SageLM.Tests.dll"
if (-not (Test-Path $TestDll)) {
    $Failed += "테스트 DLL 없음: $TestDll"
} else {
    $TestPlatform = if ($Platform -eq 'Win32') { 'x86' } else { 'x64' }
    & $VSTest $TestDll "/Platform:$TestPlatform"
    if ($LASTEXITCODE -ne 0) { $Failed += '단위 테스트' }
}

# 결과 -----------------------------------------------------------------------
Write-Step '결과'
if ($Failed.Count -gt 0) {
    $Failed | ForEach-Object { Write-Host "실패: $_" -ForegroundColor Red }
    exit 1
}
Write-Host '모두 통과' -ForegroundColor Green
exit 0
