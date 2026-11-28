# Publish only after a real Windows desktop installation and launch test.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Output,
    [ValidatePattern('^v0\.1\.6-windows-test\.[0-9]+$')][string]$Tag='v0.1.6-windows-test.1',
    [Parameter(Mandatory=$true)][switch]$DesktopTestPassed
)
$ErrorActionPreference='Stop'
if (-not $DesktopTestPassed) { throw 'Complete Windows install, desktop launch and uninstall tests first.' }
$Output=(Resolve-Path -LiteralPath $Output).Path
$setup=Join-Path $Output 'NEXUS-VR-Setup.exe'
$sums=Join-Path $Output 'SHA256SUMS.txt'
$meta=Join-Path $Output 'build-info.json'
foreach ($file in @($setup,$sums,$meta)) {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing $file" }
}
$info=Get-Content -LiteralPath $meta -Raw | ConvertFrom-Json
$hash=(Get-FileHash -LiteralPath $setup -Algorithm SHA256).Hash.ToLowerInvariant()
if ($info.sha256 -ne $hash -or (Get-Content -LiteralPath $sums -Raw).Trim() -ne "$hash  NEXUS-VR-Setup.exe") { throw 'SHA256 mismatch.' }
if ($info.commit -notmatch '^[0-9a-f]{40}$' -or $info.platform -ne 'Win64' -or $info.version -ne '0.1.6') { throw 'Invalid build metadata.' }
$repo='philippe015/NEXUS-VR'
& gh auth status
if ($LASTEXITCODE -ne 0) { throw 'Authenticate GitHub CLI first.' }
# Verify the exact source commit is on the published main branch.
$comparison = & gh api "repos/$repo/compare/$($info.commit)...main" --jq '.status'
if ($LASTEXITCODE -ne 0 -or $comparison -notin @('identical','ahead')) { throw 'Source commit not verified on main.' }
# Avoid overwriting or reusing an existing tag.
$tags = & gh api "repos/$repo/git/matching-refs/tags/$Tag" --jq '.[].ref'
if ($LASTEXITCODE -ne 0 -or @($tags) -contains "refs/tags/$Tag") { throw 'Tag already exists or could not be checked. Choose a new test number.' }
$notes=@"
Preversion NEXUS VR $($info.version) pour Windows 11 x64. Installation hors ligne,
lancement et desinstallation verifies sur un Windows sans outils de developpement.

## Installation

1. Telecharger NEXUS-VR-Setup.exe et SHA256SUMS.txt.
2. Comparer l'empreinte SHA-256 du fichier avec SHA256SUMS.txt. L'installateur de test est non signe.
3. Lancer NEXUS-VR-Setup.exe. Le redistribuable Visual C++ x64 est inclus.
4. Ouvrir **Nexus City - Desktop** depuis le menu Demarrer. Utiliser ZQSD et la souris.

Les essais Meta Quest 3, OpenXR, SteamVR, LAN et performances sont suivis separement.
"@
& gh release create $Tag $setup $sums $meta --repo $repo --target $info.commit --title "NEXUS VR $Tag" --prerelease --notes $notes
if ($LASTEXITCODE -ne 0) { throw 'Release creation failed. Check GitHub before retrying; do not overwrite assets.' }
& gh release view $Tag --repo $repo --json url,isPrerelease,assets
