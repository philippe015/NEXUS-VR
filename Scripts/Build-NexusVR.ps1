# NEXUS VR - Windows UE 5.9 build helper. Run from a normal PowerShell session.
[CmdletBinding()]
param(
    [string]$EngineRoot = 'D:\UnrealEngine\UE_5.9',
    [ValidateSet('Check','Editor','Package')][string]$Stage = 'Check',
    [string]$Output = '',
    [ValidateRange(1,2)][int]$MaxParallelActions = 1
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$project = Join-Path $root 'NexusVR.uproject'
$build = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$uat = Join-Path $EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat'
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$versionFile = Join-Path $EngineRoot 'Engine\Build\Build.version'
foreach ($file in @($project,$build,$uat,$editor,$versionFile)) {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
        throw "Missing required file: $file. Install Unreal Engine 5.9 and check -EngineRoot."
    }
}
$version = Get-Content -LiteralPath $versionFile -Raw | ConvertFrom-Json
if ($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 9 -or $version.PatchVersion -ne 0) {
    throw 'This prototype requires Unreal Engine 5.9.0.'
}
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) { throw 'Install Visual Studio 2022 with C++ game development.' }
$vs = & $vswhere -latest -products '*' -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Visual Studio 2022 C++ tools not found.' }
Write-Host "UE $($version.MajorVersion).$($version.MinorVersion).$($version.PatchVersion) | VS: $vs"
$turnkeyLog = Join-Path $root 'Saved\NexusBuild\Turnkey-Win64.log'
New-Item -Path (Split-Path -Parent $turnkeyLog) -ItemType Directory -Force | Out-Null
$turnkeyOutput = & $uat Turnkey -command=VerifySdk -platform=Win64 "-project=$project" -unattended -utf8output 2>&1
$turnkeyOutput | Tee-Object -FilePath $turnkeyLog
if ($LASTEXITCODE -ne 0 -or (($turnkeyOutput -join "`n") -notmatch 'Win64:\s*\(Status=Valid')) {
    throw "Turnkey n’a pas confirmé le SDK Win64. Voir $turnkeyLog"
}
if ($Stage -eq 'Check') { Write-Host 'UE 5.9.0, VS C++ et SDK Win64 validés par Turnkey.'; return }
$ubtArgs = @("-MaxParallelActions=$MaxParallelActions",'-NoUBA','-NoUBALocal')
$logDir = Join-Path $root 'Saved\NexusBuild'
New-Item -Path $logDir -ItemType Directory -Force | Out-Null
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss-fff'
function Invoke-NexusTool([string]$Tool,[string[]]$ToolArgs,[string]$LogFile) {
    $oldCommit = $env:NEXUS_GIT_COMMIT
    try {
        Push-Location $root
        $sourceCommit = (& git rev-parse HEAD).Trim()
        if ($LASTEXITCODE -ne 0 -or $sourceCommit -notmatch '^[0-9a-f]{40}$') { throw 'Could not determine source commit for diagnostics.' }
        $env:NEXUS_GIT_COMMIT = $sourceCommit
        & $Tool @ToolArgs 2>&1 | Tee-Object -FilePath $LogFile
        if ($LASTEXITCODE -ne 0) { throw "Build failed ($LASTEXITCODE). Log: $LogFile" }
    } finally {
        $env:NEXUS_GIT_COMMIT = $oldCommit
        Pop-Location
    }
}
$editorArgs = @('NexusVREditor','Win64','Development',"-Project=$project",'-WaitMutex') + $ubtArgs
if ($Stage -eq 'Editor') {
    Invoke-NexusTool $build $editorArgs (Join-Path $logDir "Editor-$stamp.log")
    Write-Host 'Editor build succeeded. Open NexusVR.uproject and generate the assets using Scripts/setup_vr_test.py before packaging.'
    return
}
$required = @('Content\NexusVR\Maps\VRTest.umap','Content\NexusVR\Maps\NexusCity.umap','Content\NexusVR\Input\IMC_NexusVR.uasset')
foreach ($action in @('IA_MoveForward','IA_MoveRight','IA_Turn','IA_LeftGrip','IA_RightGrip','IA_Teleport','IA_Menu')) {
    $required += "Content\NexusVR\Input\$action.uasset"
}
foreach ($rel in $required) {
    if (-not (Test-Path -LiteralPath (Join-Path $root $rel) -PathType Leaf)) { throw "Missing asset $rel. Generate and save assets in Unreal Editor first." }
}
if (-not $Output) { $Output = Join-Path $root "Saved\NexusPackages\$stamp" }
$Output = [IO.Path]::GetFullPath($Output)
if (Test-Path -LiteralPath $Output) {
    if (-not (Test-Path -LiteralPath $Output -PathType Container) -or @(Get-ChildItem -LiteralPath $Output -Force).Count -gt 0) {
        throw 'Choose a new or empty package output directory.'
    }
}
New-Item -ItemType Directory -Path $Output -Force | Out-Null
# The cook commandlet uses the fixed reserved-thread count. Reserving all logical
# cores leaves Unreal's minimum of one local shader worker on this workstation.
$cookArgs = "-ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=$([Environment]::ProcessorCount)"
# UAT applies UbtArgs to the game target but omits them for the editor target.
Invoke-NexusTool $build $editorArgs (Join-Path $logDir "Editor-$stamp.log")
Invoke-NexusTool $uat @('BuildCookRun',"-project=$project",'-noP4','-platform=Win64','-clientconfig=Development','-build','-skipbuildeditor','-cook','-stage','-pak','-prereqs','-archive',"-archivedirectory=$Output",'-unattended','-utf8output','-MapsToCook=/Game/NexusVR/Maps/VRTest+/Game/NexusVR/Maps/NexusCity',"-UbtArgs=$($ubtArgs -join ' ')","-AdditionalCookerOptions=$cookArgs") (Join-Path $logDir "Package-$stamp.log")
$exe = @(Get-ChildItem -LiteralPath $Output -Recurse -File -Filter 'NexusVR.exe')
if ($exe.Count -eq 0) { throw 'Packaging returned successfully but NexusVR.exe was not found.' }
Write-Host 'Package generated. Runtime and headset validation are still required.'
$exe | Select-Object -ExpandProperty FullName
