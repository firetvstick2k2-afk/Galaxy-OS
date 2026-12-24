#!/usr/bin/env bash
set -euo pipefail

EXPECTED_REPOSITORY="firetvstick2k2-afk/Galaxy-OS"
EXPECTED_BRANCH="dev/first-build-preparation"
PROTECTED_REFERENCE="firetvstick2k2-afk/ats-mini-dev"

fail() {
  printf '\n[REPO GUARD] BLOCKED: %s\n' "$1" >&2
  exit 1
}

command -v git >/dev/null 2>&1 || fail "Git wurde nicht gefunden."
ROOT="$(git rev-parse --show-toplevel 2>/dev/null)" || fail "Kein Git-Repository im aktuellen Workspace."
REMOTE="$(git -C "$ROOT" remote get-url origin 2>/dev/null)" || fail "Remote 'origin' fehlt."
BRANCH="$(git -C "$ROOT" branch --show-current 2>/dev/null)"

# Normalize HTTPS and SSH GitHub remotes to owner/repository.
NORMALIZED_REMOTE="$(printf '%s' "$REMOTE" \
  | sed -E 's#^https://github\.com/##; s#^git@github\.com:##; s#^ssh://git@github\.com/##; s#\.git$##')"

[ "$NORMALIZED_REMOTE" = "$EXPECTED_REPOSITORY" ] || {
  if [ "$NORMALIZED_REMOTE" = "$PROTECTED_REFERENCE" ]; then
    fail "ATS Mini Dev ist ein schreibgeschütztes Referenzsystem. Keine Änderungen zulässig."
  fi
  fail "Falsches Repository. Erwartet: $EXPECTED_REPOSITORY | Erkannt: $NORMALIZED_REMOTE"
}

[ "$BRANCH" = "$EXPECTED_BRANCH" ] || fail "Falscher Branch. Erwartet: $EXPECTED_BRANCH | Erkannt: ${BRANCH:-DETACHED/UNBEKANNT}"

printf '[REPO GUARD] OK\n'
printf 'Repository: %s\n' "$NORMALIZED_REMOTE"
printf 'Branch:     %s\n' "$BRANCH"
printf 'Schreibziel: Galaxy-OS / %s\n' "$EXPECTED_BRANCH"
printf 'ATS Mini Dev: GESPERRT (nur lesender Referenzzugriff)\n'
