# Run on Windows 11 with Unreal Engine 5.9, VS C++ and Inno Setup 6.3+.
[CmdletBinding()]
param(
    [string]$EngineRoot = 'D:\UnrealEngine\UE_5.9',
    [string]$InnoCompiler = '',
    [string]$Output = '',
    [ValidateSet('0.1.6','0.1.7')][string]$Version = '0.1.6',
    [ValidateRange(1,99)][int]$ReleaseNumber = 1,
    [ValidateRange(1,2)][int]$MaxParallelActions = 1
)
$ErrorActionPreference = 'Stop'
if ($env:OS -ne 'Windows_NT') { throw 'Windows build host required.' }
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
Push-Location $root
try {
    $commit = (& git rev-parse HEAD).Trim()
    if ($LASTEXITCODE -ne 0 -or $commit -notmatch '^[0-9a-f]{40}$') { throw 'Git checkout required.' }
    $sourceBranch = (& git branch --show-current).Trim()
    if (($Version -eq '0.1.6' -and $sourceBranch -ne 'main') -or
        ($Version -eq '0.1.7' -and $sourceBranch -ne 'vr-0.1.7')) {
        throw "Version $Version must be built from its designated source branch; current branch: $sourceBranch"
    }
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
    if ($Version -eq '0.1.7') {
        $compiler = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
        if (-not (Test-Path -LiteralPath $compiler -PathType Leaf)) {
            throw 'The .NET Framework C# compiler is required to build the Windows launcher.'
        }
    }
    if (-not $Output) { $Output = Join-Path 'D:\NexusBuilds' ('NEXUS-VR-' + $Version + '-Release-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff')) }
    $tag = if ($Version -eq '0.1.6') { "v0.1.6-windows-test.$ReleaseNumber" } else { "v0.1.7-vr-test.$ReleaseNumber" }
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
    if ($Version -eq '0.1.7') {
        $launcherSource = Join-Path $root 'Installer\NexusLauncher.cs'
        $launcherExe = Join-Path $gameRoot 'NexusLauncher.exe'
        & $compiler /nologo /target:winexe /platform:x64 /codepage:65001 /reference:System.Windows.Forms.dll /reference:System.Drawing.dll "/out:$launcherExe" $launcherSource
        if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $launcherExe -PathType Leaf)) {
            throw 'NEXUS VR launcher compilation failed.'
        }
    }
    $iss = Join-Path $root 'Installer\NexusVR.iss'
    & $InnoCompiler "/DPackageDir=$gameRoot" "/DSetupOutput=$Output" "/DAppVersion=$Version" $iss
    if ($LASTEXITCODE -ne 0) { throw 'Inno Setup compilation failed.' }
    $setup = Join-Path $Output 'NEXUS-VR-Setup.exe'
    if (-not (Test-Path -LiteralPath $setup -PathType Leaf)) { throw 'Installer missing.' }
    $hash = (Get-FileHash -LiteralPath $setup -Algorithm SHA256).Hash.ToLowerInvariant()
    "$hash  NEXUS-VR-Setup.exe" | Set-Content -LiteralPath (Join-Path $Output 'SHA256SUMS.txt') -Encoding ascii
    $branch = $sourceBranch
    $engineInfo = Get-Content -LiteralPath (Join-Path $EngineRoot 'Engine\Build\Build.version') -Raw | ConvertFrom-Json
    [ordered]@{commit=$commit;branch=$branch;tag=$tag;sha256=$hash;version=$Version;configuration='Development';platform='Win64';engine="5.9.0-$($engineInfo.Changelist)";signed=$false;experimental=$true;automaticReporting='local queue; HTTPS endpoint unset; no uploads'} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $Output 'build-info.json') -Encoding ascii
    $notes = if ($Version -eq '0.1.6') {
        @("# NEXUS VR $tag",'', 'Préversion expérimentale Windows 11 x64. Installation hors ligne et recette propre requises avant publication.', '', 'Quest 3/OpenXR, SteamVR et performances VR ne sont pas validés.') -join "`n"
    } else {
        @("# NEXUS VR $tag",'', 'Préversion expérimentale issue de la branche vr-0.1.7.', '', 'Le lanceur propose Écran PC, SteamVR et Meta Quest Link pour Nexus City et VRTest. Il affiche le runtime OpenXR configuré et indique si le jeu détecte le casque et active le rendu stéréo. Les réglages OpenXR de Windows restent sous le contrôle de l’utilisateur.', '', 'Les rapports automatiques restent désactivés faute de consentement et d’endpoint HTTPS configuré; le récepteur n’est pas déployé.', '', 'N’inclut aucune déclaration de validation Quest 3, SteamVR, OpenXR matériel, confort ni cadence 72/90 Hz tant que ces essais ne sont pas réalisés.') -join "`n"
    }
    Set-Content -LiteralPath (Join-Path $Output 'RELEASE-NOTES.md') -Value $notes -Encoding utf8
    Write-Host "Installer: $setup"
    Write-Host 'Test install, desktop launch and uninstall before publishing. OpenXR and LAN require separate tests.'
} finally { Pop-Location }
