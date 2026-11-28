[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$OutputDirectory,
    [string]$ProjectDirectory = (Join-Path $PSScriptRoot '..'),
    [string]$EngineRoot = 'D:\UnrealEngine\UE_5.9'
)

$ErrorActionPreference = 'Stop'
$destination = [System.IO.Path]::GetFullPath($OutputDirectory)
New-Item -ItemType Directory -Path $destination -Force | Out-Null

$warnings = [System.Collections.Generic.List[string]]::new()
try { $os = Get-CimInstance Win32_OperatingSystem } catch { $os = $null; $warnings.Add("WMI Windows non disponible: $($_.Exception.Message)") }
try { $computer = Get-CimInstance Win32_ComputerSystem } catch { $computer = $null; $warnings.Add("WMI ordinateur non disponible: $($_.Exception.Message)") }
try { $cpuLoad = @(Get-CimInstance Win32_Processor | Select-Object Name, LoadPercentage) }
catch { $cpuLoad = @(); $warnings.Add("Charge CPU non disponible: $($_.Exception.Message)") }
try {
    $thermalZones = @(Get-CimInstance -Namespace 'root/wmi' -ClassName MSAcpi_ThermalZoneTemperature |
        Select-Object InstanceName, CurrentTemperature)
} catch { $thermalZones = @(); $warnings.Add('Capteurs thermiques ACPI non disponibles.') }
try { $gpus = @(Get-CimInstance Win32_VideoController | Select-Object Name, DriverVersion, DriverDate, AdapterRAM) }
catch { $gpus = @(); $warnings.Add("Inventaire GPU non disponible: $($_.Exception.Message)") }
$gpuTelemetry = @()
$nvidiaSmi = Get-Command 'nvidia-smi.exe' -ErrorAction SilentlyContinue
if ($nvidiaSmi) {
    $query = & $nvidiaSmi.Source '--query-gpu=name,temperature.gpu,utilization.gpu,memory.used,memory.total' '--format=csv,noheader,nounits' 2>$null
    if ($LASTEXITCODE -eq 0) { $gpuTelemetry = @($query) }
    else { $warnings.Add('nvidia-smi est présent, mais la télémétrie GPU a échoué.') }
}
$diskTelemetry = foreach ($letter in @('C','D')) {
    try {
        $drive = [System.IO.DriveInfo]::new("$letter`:\")
        if ($drive.IsReady) {
            [pscustomobject]@{ Drive = $drive.Name; FreeBytes = $drive.AvailableFreeSpace; TotalBytes = $drive.TotalSize }
        }
    } catch { $warnings.Add("Espace disque $letter`: indisponible.") }
}
$runtimeKeys = @(
    'HKLM:\SOFTWARE\Khronos\OpenXR\1',
    'HKLM:\SOFTWARE\WOW6432Node\Khronos\OpenXR\1',
    'HKCU:\SOFTWARE\Khronos\OpenXR\1'
)
$runtimes = foreach ($key in $runtimeKeys) {
    if (Test-Path -LiteralPath $key) {
        try {
            $value = Get-ItemProperty -LiteralPath $key
            [pscustomobject]@{ RegistryPath = $key; ActiveRuntime = $value.ActiveRuntime }
        } catch { $warnings.Add("Lecture du runtime OpenXR refusée pour $key") }
    }
}
$runtimeManifests = foreach ($runtime in @($runtimes)) {
    if ($runtime.ActiveRuntime -and (Test-Path -LiteralPath $runtime.ActiveRuntime)) {
        try {
            [pscustomobject]@{
                Path = $runtime.ActiveRuntime
                Manifest = Get-Content -LiteralPath $runtime.ActiveRuntime -Raw | ConvertFrom-Json
            }
        } catch { $warnings.Add("Manifest OpenXR illisible: $($runtime.ActiveRuntime)") }
    }
}
$processes = @(Get-Process -Name NexusVR -ErrorAction SilentlyContinue |
    Select-Object ProcessName, Id, CPU, StartTime, WorkingSet64)

$report = [ordered]@{
    CapturedAt = (Get-Date).ToString('o')
    Windows = [ordered]@{
        Caption = if ($os) { $os.Caption } else { [System.Runtime.InteropServices.RuntimeInformation]::OSDescription }
        Version = if ($os) { $os.Version } else { [Environment]::OSVersion.Version.ToString() }
        BuildNumber = if ($os) { $os.BuildNumber } else { $null }
        Architecture = if ($os) { $os.OSArchitecture } else { [System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture.ToString() }
        TotalVisibleMemoryBytes = if ($os) { $os.TotalVisibleMemorySize * 1KB } else { $null }
        FreePhysicalMemoryBytes = if ($os) { $os.FreePhysicalMemory * 1KB } else { $null }
        HypervisorPresent = if ($computer) { $computer.HypervisorPresent } else { $null }
    }
    Cpu = $cpuLoad
    ThermalZonesACPI = @($thermalZones)
    GPUs = $gpus
    GpuTelemetryNvidiaSmi = @($gpuTelemetry)
    Disk = @($diskTelemetry)
    OpenXRRuntimeRegistry = @($runtimes)
    OpenXRRuntimeManifests = @($runtimeManifests)
    NexusVRProcesses = $processes
    EngineBuildVersion = if (Test-Path -LiteralPath (Join-Path $EngineRoot 'Engine\Build\Build.version')) {
        Get-Content -LiteralPath (Join-Path $EngineRoot 'Engine\Build\Build.version') -Raw | ConvertFrom-Json
    } else { $null }
    CollectionWarnings = @($warnings)
}
$report | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $destination 'system.json') -Encoding utf8

$logRoots = @(
    (Join-Path $ProjectDirectory 'Saved\Logs'),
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
