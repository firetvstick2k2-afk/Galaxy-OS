$ErrorActionPreference = "Stop"

$expectedRepository = "firetvstick2k2-afk/Galaxy-OS"
$expectedBranch = "dev/first-build-preparation"
$protectedReference = "firetvstick2k2-afk/ats-mini-dev"

function Stop-RepoGuard([string]$reason) {
    Write-Error "[REPO GUARD] BLOCKED: $reason"
    exit 1
}

$root = git rev-parse --show-toplevel 2>$null
if ($LASTEXITCODE -ne 0 -or -not $root) {
    Stop-RepoGuard "Kein Git-Repository im aktuellen Workspace."
}

$remote = git -C $root remote get-url origin 2>$null
if ($LASTEXITCODE -ne 0 -or -not $remote) {
    Stop-RepoGuard "Remote 'origin' fehlt."
}

$branch = git -C $root branch --show-current 2>$null
if ($LASTEXITCODE -ne 0) {
    Stop-RepoGuard "Aktiver Branch konnte nicht ermittelt werden."
}

$normalizedRemote = $remote.Trim()
$normalizedRemote = $normalizedRemote -replace '^https://github\.com/', ''
$normalizedRemote = $normalizedRemote -replace '^git@github\.com:', ''
$normalizedRemote = $normalizedRemote -replace '^ssh://git@github\.com/', ''
$normalizedRemote = $normalizedRemote -replace '\.git$', ''

if ($normalizedRemote -ne $expectedRepository) {
    if ($normalizedRemote -eq $protectedReference) {
        Stop-RepoGuard "ATS Mini Dev ist ein schreibgeschuetztes Referenzsystem. Keine Aenderungen zulaessig."
    }
    Stop-RepoGuard "Falsches Repository. Erwartet: $expectedRepository | Erkannt: $normalizedRemote"
}

if ($branch -ne $expectedBranch) {
    if (-not $branch) { $branch = "DETACHED/UNBEKANNT" }
    Stop-RepoGuard "Falscher Branch. Erwartet: $expectedBranch | Erkannt: $branch"
}

Write-Host "[REPO GUARD] OK" -ForegroundColor Green
Write-Host "Repository: $normalizedRemote"
Write-Host "Branch:     $branch"
Write-Host "Schreibziel: Galaxy-OS / $expectedBranch"
Write-Host "ATS Mini Dev: GESPERRT (nur lesender Referenzzugriff)"
