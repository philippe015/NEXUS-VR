# Run on Windows 11 with Unreal Engine 5.9, VS C++ and Inno Setup 6.3+.
[CmdletBinding()]
param(
    [string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.9',
    [string]$InnoCompiler = '',
    [string]$Output = '',
    [ValidateRange(1,2)][int]$MaxParallelActions = 1
)
$ErrorActionPreference = 'Stop'
if ($env:OS -ne 'Windows_NT') { throw 'Windows build host required.' }
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
Push-Location $root
try {
    $commit = (& git rev-parse HEAD).Trim()
    if ($LASTEXITCODE -ne 0 -or $commit -notmatch '^[0-9a-f]{40}$') { throw 'Git checkout required.' }
    $dirty = @(git status --porcelain)
    if ($LASTEXITCODE -ne 0 -or $dirty.Count -gt 0) { throw 'Use a clean checkout of the published sources before packaging.' }
    if (-not $InnoCompiler) {
        $cmd = Get-Command ISCC.exe -ErrorAction SilentlyContinue
        if ($cmd) { $InnoCompiler = $cmd.Source }
        else {
            $candidates = @(
                (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'),
                (Join-Path $env:ProgramFiles 'Inno Setup 6\ISCC.exe'),
                (Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe')
            )
            $InnoCompiler = $candidates | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
        }
    }
    if (-not $InnoCompiler -or -not (Test-Path -LiteralPath $InnoCompiler -PathType Leaf)) { throw 'Install Inno Setup 6.3+ or specify -InnoCompiler.' }
    if (-not $Output) { $Output = Join-Path $root ('Saved\NexusWindowsRelease\' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff')) }
    $Output = [IO.Path]::GetFullPath($Output)
    if (Test-Path -LiteralPath $Output) { throw 'Choose a new output directory.' }
    New-Item -ItemType Directory -Path $Output | Out-Null
    $package = Join-Path $Output 'Package'
    & (Join-Path $PSScriptRoot 'Build-NexusVR.ps1') -Stage Package -EngineRoot $EngineRoot -Output $package -MaxParallelActions $MaxParallelActions
    $roots = @(Get-ChildItem -LiteralPath $package -Recurse -File -Filter 'NexusVR.exe' | Where-Object {
        (Test-Path -LiteralPath (Join-Path $_.DirectoryName 'Engine') -PathType Container) -and
        (Test-Path -LiteralPath (Join-Path $_.DirectoryName 'NexusVR') -PathType Container)
    })
    if ($roots.Count -ne 1) { throw 'Expected exactly one complete staged game with root launcher, Engine and NexusVR directories.' }
    $gameRoot = $roots[0].DirectoryName
    $runtime = Join-Path $gameRoot 'Engine\Extras\Redist\en-us\vc_redist.x64.exe'
    if (-not (Test-Path -LiteralPath $runtime -PathType Leaf)) {
        throw 'The UE 5.9.0 Win64 package did not stage the required Visual C++ x64 redistributable.'
    }
    $containers = @(Get-ChildItem -LiteralPath (Join-Path $gameRoot 'NexusVR') -Recurse -File | Where-Object { $_.Extension -in @('.pak','.ucas') })
    if ($containers.Count -eq 0) { throw 'Cooked game containers not found.' }
    $iss = Join-Path $root 'Installer\NexusVR.iss'
    & $InnoCompiler "/DPackageDir=$gameRoot" "/DSetupOutput=$Output" $iss
    if ($LASTEXITCODE -ne 0) { throw 'Inno Setup compilation failed.' }
    $setup = Join-Path $Output 'NEXUS-VR-Setup.exe'
    if (-not (Test-Path -LiteralPath $setup -PathType Leaf)) { throw 'Installer missing.' }
    $hash = (Get-FileHash -LiteralPath $setup -Algorithm SHA256).Hash.ToLowerInvariant()
    "$hash  NEXUS-VR-Setup.exe" | Set-Content -LiteralPath (Join-Path $Output 'SHA256SUMS.txt') -Encoding ascii
    [ordered]@{commit=$commit;sha256=$hash;version='0.1.6';configuration='Development';platform='Win64';signed=$false} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $Output 'build-info.json') -Encoding ascii
    Write-Host "Installer: $setup"
    Write-Host 'Test install, desktop launch and uninstall before publishing. OpenXR and LAN require separate tests.'
} finally { Pop-Location }
