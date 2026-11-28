[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$OutputDirectory
)

$ErrorActionPreference = 'Stop'
$destination = [System.IO.Path]::GetFullPath($OutputDirectory)
New-Item -ItemType Directory -Path $destination -Force | Out-Null

$os = Get-CimInstance Win32_OperatingSystem
$computer = Get-CimInstance Win32_ComputerSystem
$gpus = @(Get-CimInstance Win32_VideoController | Select-Object Name, DriverVersion, DriverDate, AdapterRAM)
$runtimeKeys = @(
    'HKLM:\SOFTWARE\Khronos\OpenXR\1',
    'HKLM:\SOFTWARE\WOW6432Node\Khronos\OpenXR\1',
    'HKCU:\SOFTWARE\Khronos\OpenXR\1'
)
$runtimes = foreach ($key in $runtimeKeys) {
    if (Test-Path -LiteralPath $key) {
        $value = Get-ItemProperty -LiteralPath $key
        [pscustomobject]@{ RegistryPath = $key; ActiveRuntime = $value.ActiveRuntime }
    }
}
$processes = @(Get-Process -Name NexusVR -ErrorAction SilentlyContinue |
    Select-Object ProcessName, Id, CPU, StartTime, WorkingSet64)

$report = [ordered]@{
    CapturedAt = (Get-Date).ToString('o')
    Windows = [ordered]@{
        Caption = $os.Caption
        Version = $os.Version
        BuildNumber = $os.BuildNumber
        Architecture = $os.OSArchitecture
        TotalVisibleMemoryBytes = $os.TotalVisibleMemorySize * 1KB
        FreePhysicalMemoryBytes = $os.FreePhysicalMemory * 1KB
        HypervisorPresent = $computer.HypervisorPresent
    }
    GPUs = $gpus
    OpenXRRuntimeRegistry = @($runtimes)
    NexusVRProcesses = $processes
}
$report | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $destination 'system.json') -Encoding utf8

$logRoots = @(
    (Join-Path $env:LOCALAPPDATA 'NexusVR\Saved\Logs'),
    (Join-Path $env:LOCALAPPDATA 'NexusVR\NexusVR\Saved\Logs'),
    (Join-Path $env:USERPROFILE 'AppData\Local\NexusVR\Saved\Logs')
) | Select-Object -Unique
$logs = foreach ($root in $logRoots) {
    if (Test-Path -LiteralPath $root) {
        Get-ChildItem -LiteralPath $root -File -Filter '*.log' -ErrorAction SilentlyContinue
    }
}
foreach ($log in ($logs | Sort-Object LastWriteTime -Descending | Select-Object -First 8)) {
    Copy-Item -LiteralPath $log.FullName -Destination $destination -Force
}

Write-Output "Diagnostics locaux enregistrés dans : $destination"
Write-Output 'Aucun paramètre système ou runtime OpenXR n’a été modifié.'
