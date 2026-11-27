# Launch a packaged Windows build, not the Unreal Editor.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Exe,
    [ValidateSet('Solo','Host','Join')][string]$Mode='Solo',
    [string]$Address='127.0.0.1',
    [ValidateRange(1024,65535)][int]$Port=7777,
    [ValidateSet('VRTest','NexusCity')][string]$SoloMap='VRTest',
    [switch]$Desktop
)
$ErrorActionPreference='Stop'
$game=(Resolve-Path -LiteralPath $Exe).Path
if (-not (Test-Path -LiteralPath $game -PathType Leaf) -or [IO.Path]::GetExtension($game) -ne '.exe') {
    throw 'Select the packaged NexusVR.exe.'
}
$map='/Game/NexusVR/Maps/VRTest'
$displayFlag=if ($Desktop) { '-nohmd' } else { '-vr' }
switch ($Mode) {
    'Solo' { $argsList=@("/Game/NexusVR/Maps/$SoloMap",$displayFlag,'-log') }
    'Host' { $argsList=@("$map`?listen","-port=$Port",$displayFlag,'-log') }
    'Join' {
        $ip=$null
        if (-not [Net.IPAddress]::TryParse($Address,[ref]$ip) -or $ip.AddressFamily -ne [Net.Sockets.AddressFamily]::InterNetwork) {
            throw 'Enter a valid IPv4 address of the host.'
        }
        $argsList=@("${ip}:${Port}",$displayFlag,'-log')
    }
}
Start-Process -FilePath $game -ArgumentList $argsList -WorkingDirectory (Split-Path -Parent $game)
