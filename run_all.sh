#!/usr/bin/env bash
#
# run_all.sh — Test runner for tpcc
# Place this script in the project *root* directory.
#
# Directory layout (relative to project root):
#   bin/tpcc          — exécutable compilateur
#   test/good/        — programmes valides (rc 0)
#   test/syn-err/     — erreurs syntaxiques (rc 1)
#   test/sem-err/     — erreurs sémantiques (rc 2)
#   test/warn/        — compile avec warnings (rc 0)
#
# Usage:
#   ./run_all.sh            # utilise bin/tpcc par défaut
#   ./run_all.sh path/tpcc  # chemin personnalisé
#
set -euo pipefail

COMPILER=${1:-bin/tpcc}
TIMEOUT=20

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TEST_DIR="$ROOT_DIR/test"

GREEN="\033[32m"
RED="\033[31m"
NC="\033[0m"

declare -A EXPECTED=(
  [good]=0
  [syn-err]=1
  [sem-err]=2
  [warn]=0
)

declare -A PASS
declare -A TOTAL

report() {
  local ok=$1 file=$2 detail=$3
  if [[ $ok == 1 ]]; then
    printf "  %bPASS%b %s\n" "$GREEN" "$NC" "$file"
  else
    printf "  %bFAIL%b %s %s\n" "$RED" "$NC" "$file" "$detail"
  fi
}

run_cat() {
  local cat=$1
  local dir="$TEST_DIR/$cat"
  local expect=${EXPECTED[$cat]}
  PASS[$cat]=0
  TOTAL[$cat]=0
  [[ -d $dir ]] || { echo "(dossier $dir manquant)"; return; }

  for src in "$dir"/*.tpc; do
    [[ -e $src ]] || continue
    TOTAL[$cat]=$(( TOTAL[$cat]+1 ))
    timeout $TIMEOUT "$COMPILER" < "$src" >/dev/null 2>&1
    rc=$?
    if [[ $rc -eq $expect ]]; then
      PASS[$cat]=$(( PASS[$cat]+1 ))
      report 1 "${src##*/}" ""
    else
      report 0 "${src##*/}" "(rc=$rc, attendu=$expect)"
    fi
  done
}

echo "================================="
echo "Test runner TPC-C"
echo "Compiler : $COMPILER"
echo "Tests     : $TEST_DIR"
echo "================================="

cats=(good syn-err sem-err warn)
for c in "${cats[@]}"; do
  echo -e "\n== $c =="
  run_cat "$c"
done

echo -e "\n----------- Résumé -----------"
printf "%-8s %s\n" "Cat." "Pass / Total"
for c in "${cats[@]}"; do
  printf "%-8s %d / %d\n" "$c" "${PASS[$c]}" "${TOTAL[$c]}"
done
echo "--------------------------------"
