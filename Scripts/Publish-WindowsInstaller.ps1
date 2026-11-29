# Publish a numbered experimental Windows build after the matching real tests.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Output,
    [ValidateSet('0.1.6','0.1.7')][string]$Version='0.1.6',
    [ValidateRange(1,99)][int]$ReleaseNumber=1,
    [switch]$DesktopTestPassed,
    [switch]$OfflineTestPassed,
    [switch]$CppBuildPassed,
    [switch]$PackagedSmokeTestPassed
)
$ErrorActionPreference='Stop'
if ($Version -eq '0.1.6' -and (-not $DesktopTestPassed -or -not $OfflineTestPassed)) {
    throw 'v0.1.6 nécessite les essais réels installation/lancement/désinstallation et recette hors ligne Windows propre.'
}
if ($Version -eq '0.1.7' -and (-not $CppBuildPassed -or -not $PackagedSmokeTestPassed)) {
    throw 'v0.1.7 nécessite la compilation C++ et un smoke test réel du paquet.'
}
$tag = if ($Version -eq '0.1.6') { "v0.1.6-windows-test.$ReleaseNumber" } else { "v0.1.7-vr-test.$ReleaseNumber" }
$Output=(Resolve-Path -LiteralPath $Output).Path
$setup=Join-Path $Output 'NEXUS-VR-Setup.exe'
$sums=Join-Path $Output 'SHA256SUMS.txt'
$meta=Join-Path $Output 'build-info.json'
$releaseNotes=Join-Path $Output 'RELEASE-NOTES.md'
foreach ($file in @($setup,$sums,$meta,$releaseNotes)) {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Fichier requis absent : $file" }
}
$info=Get-Content -LiteralPath $meta -Raw | ConvertFrom-Json
$hash=(Get-FileHash -LiteralPath $setup -Algorithm SHA256).Hash.ToLowerInvariant()
if ($info.sha256 -ne $hash -or (Get-Content -LiteralPath $sums -Raw).Trim() -ne "$hash  NEXUS-VR-Setup.exe") { throw 'SHA-256 incorrect.' }
if ($info.commit -notmatch '^[0-9a-f]{40}$' -or $info.platform -ne 'Win64' -or $info.version -ne $Version -or $info.tag -ne $tag) { throw 'Métadonnées de build incompatibles.' }
if ($Version -eq '0.1.6' -and $info.branch -ne 'main') { throw 'v0.1.6 doit provenir de main.' }
if ($Version -eq '0.1.7' -and $info.branch -ne 'vr-0.1.7') { throw 'v0.1.7 doit provenir de vr-0.1.7.' }
if ($Version -eq '0.1.6') {
    $info | Add-Member -NotePropertyName desktopInstallLaunchUninstall -NotePropertyValue 'validated' -Force
    $info | Add-Member -NotePropertyName offlineCleanWindows11 -NotePropertyValue 'validated' -Force
} else {
    $info | Add-Member -NotePropertyName cppBuild -NotePropertyValue 'validated' -Force
    $info | Add-Member -NotePropertyName packagedSmokeTest -NotePropertyValue 'validated' -Force
    $info | Add-Member -NotePropertyName headsetTests -NotePropertyValue 'not performed by this release gate' -Force
    $info | Add-Member -NotePropertyName automaticReporting -NotePropertyValue 'not deployed; endpoint unset; no end-to-end test' -Force
}
$info | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $meta -Encoding ascii
$repo='philippe015/NEXUS-VR'
& gh auth status
if ($LASTEXITCODE -ne 0) { throw 'Authentifiez GitHub CLI avant publication.' }
$comparison = & gh api "repos/$repo/compare/$($info.commit)...$($info.branch)" --jq '.status'
if ($LASTEXITCODE -ne 0 -or $comparison -notin @('identical','ahead')) { throw 'Le commit de build n’est pas publié sur la branche source.' }
$tags = & gh api "repos/$repo/git/matching-refs/tags/$tag" --jq '.[].ref'
if ($LASTEXITCODE -ne 0 -or @($tags) -contains "refs/tags/$tag") { throw 'Étiquette déjà utilisée ou impossible à vérifier; choisir un nouveau numéro.' }
$notes = Get-Content -LiteralPath $releaseNotes -Raw
if ($Version -eq '0.1.6') {
    $notes = $notes.Replace('Installation hors ligne et recette propre requises avant publication.', 'Installation, lancement, désinstallation et recette hors ligne Windows propre validés.')
}
$notes += @"

## Validation et limites

Build $($info.commit), Unreal Engine $($info.engine), Win64 Development. Préversion expérimentale, installateur non signé.
SHA-256: ``$hash``.
"@
if ($Version -eq '0.1.6') {
    $notes += "`nEssais Windows hors ligne et desktop déclarés réalisés par le mainteneur. Quest 3/OpenXR, SteamVR, LAN et objectifs de performances restent non validés."
} else {
    $notes += "`nCompilation C++ et smoke test empaqueté déclarés réalisés. Récepteur de rapports non déployé; aucun envoi de rapport n’est opérationnel. Les essais physiques Meta Quest 3/OpenXR et SteamVR, confort, LAN et cibles 72/90 Hz restent non validés."
}
& gh release create $tag $setup $sums $meta $releaseNotes --repo $repo --target $info.commit --title "NEXUS VR $tag" --prerelease --notes $notes
if ($LASTEXITCODE -ne 0) { throw 'Échec de publication. Vérifier GitHub avant toute nouvelle tentative; ne pas écraser les pièces jointes.' }
& gh release view $tag --repo $repo --json url,isPrerelease,assets
