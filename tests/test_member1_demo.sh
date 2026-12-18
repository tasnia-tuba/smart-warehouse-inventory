#!/usr/bin/env bash
set -euo pipefail

if [[ -z "${MEMBER1_DEMO_BIN:-}" ]]; then
    echo "Set MEMBER1_DEMO_BIN to the compiled member1_demo executable." >&2
    exit 2
fi

workdir="$(mktemp -d)"
trap 'rm -rf "$workdir"' EXIT
cd "$workdir"

# Register one product, then search by ID, name, and category.
search_output="$(
    printf '1\nP101\nRice Bag\nGrocery\n75\nLocal Supplier\n10\n4\nP101\n4\nRice\n4\nGrocery\n0\n' |
    "$MEMBER1_DEMO_BIN"
)"

expected='P101 | Rice Bag | Grocery | 75.00 | Local Supplier | reorder at 10'
search_matches="$(printf '%s\n' "$search_output" | grep -F -c "$expected" || true)"
if [[ "$search_matches" -ne 3 ]]; then
    echo "Search test failed: expected ID, name, and category searches to find the product." >&2
    printf '%s\n' "$search_output" >&2
    exit 1
fi

# Restart the program and confirm the saved product is still listed.
restart_output="$(printf '5\n0\n' | "$MEMBER1_DEMO_BIN")"
if ! printf '%s\n' "$restart_output" | grep -Fq 'P101 | Rice Bag | Grocery | 75.00'; then
    echo "Persistence test failed: product was not present after restart." >&2
    printf '%s\n' "$restart_output" >&2
    exit 1
fi

echo "Member 1 interactive search and restart tests passed."
