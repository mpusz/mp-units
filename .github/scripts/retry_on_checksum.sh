#!/usr/bin/env bash
# Runs a command and retries it, up to three attempts, when it fails because a downloaded source
# archive failed its checksum. A source archive sometimes arrives corrupted on a runner
# (`fmt-12.2.0.zip` failed in about one job per run), and Conan checks the hash only after its
# download retries are spent, so it doesn't retry that failure itself. Any other error fails at once.
#
# Usage: bash .github/scripts/retry_on_checksum.sh conan install . ...
set -o pipefail
log=$(mktemp)
trap 'rm -f "$log"' EXIT
for attempt in 1 2 3; do
  if "$@" 2>&1 | tee "$log"; then
    exit 0
  fi
  grep -q "hash failed for" "$log" || exit 1
  echo "::warning::a source download failed its checksum (attempt ${attempt}), retrying"
done
exit 1
