#!/usr/bin/env bash
set -euo pipefail

root="$(git rev-parse --show-toplevel)"
cd "${root}"

fail=0

layer_of() {
  local rel="$1"
  if [[ "${rel}" != */* ]]; then
    echo "main"
    return
  fi
  echo "${rel%%/*}"
}

allows_include() {
  local layer="$1"
  local inc="$2"
  case "${layer}" in
    common|platform)
      [[ "${inc}" =~ ^(common|platform)/ ]]
      ;;
    net|http|fs|cache|log)
      [[ "${inc}" =~ ^(common|platform|${layer})/ ]]
      ;;
    core)
      [[ "${inc}" != "main.cpp" ]]
      ;;
    main)
      return 0
      ;;
    *)
      return 1
      ;;
  esac
}

while IFS= read -r -d '' file; do
  rel="${file#src/}"
  layer="$(layer_of "${rel}")"
  includes="$(grep -E '^[[:space:]]*#include "' "${file}" || true)"
  while IFS= read -r line; do
    if [[ -z "${line}" ]]; then
      continue
    fi
    inc="${line#*\"}"
    inc="${inc%%\"*}"
    if [[ "${inc}" == *..* ]]; then
      echo "layer violation: ${file} uses parent include \"${inc}\""
      fail=1
      continue
    fi
    if ! allows_include "${layer}" "${inc}"; then
      echo "layer violation: ${file} (${layer}) includes \"${inc}\""
      fail=1
    fi
  done <<< "${includes}"
done < <(find src -type f \( -name '*.hpp' -o -name '*.cpp' \) -print0)

exit "${fail}"
