#!/usr/bin/env bash

set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
firmware_root="${project_root}/firmware"
compiler="${CXX:-c++}"
output_dir="$(mktemp -d "${TMPDIR:-/tmp}/miaopet-native-tests.XXXXXX")"

cleanup() {
  rm -r "${output_dir}"
}
trap cleanup EXIT

sources=(
  "${firmware_root}/src/GameLogic/Digimon.cpp"
  "${firmware_root}/src/content/EvolutionCatalog.cpp"
  "${firmware_root}/src/content/EvolutionStatsCatalog.cpp"
  "${firmware_root}/src/content/FusionRequirements.cpp"
  "${firmware_root}/src/content/PlayableRoster.cpp"
  "${firmware_root}/src/content/SpeciesCatalog.cpp"
  "${firmware_root}/src/features/BattleSystem.cpp"
  "${firmware_root}/src/features/EvolutionRules.cpp"
  "${firmware_root}/src/features/PetRules.cpp"
  "${firmware_root}/src/features/TimeProgress.cpp"
  "${firmware_root}/src/storage/SaveCodecV4.cpp"
  "${firmware_root}/src/visual/PetSpriteGenerator.cpp"
)

passed=0
for test_source in "${firmware_root}"/test/native/test_*.cpp; do
  test_name="$(basename "${test_source}" .cpp)"
  test_binary="${output_dir}/${test_name}"
  "${compiler}" -std=c++17 -Wall -Wextra -Werror \
    -I"${firmware_root}/test/native" \
    -I"${firmware_root}/src" \
    "${test_source}" "${sources[@]}" -o "${test_binary}"
  "${test_binary}"
  printf 'PASS %s\n' "${test_name}"
  passed=$((passed + 1))
done

printf '\n%d native tests passed.\n' "${passed}"
