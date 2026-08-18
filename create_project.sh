#!/usr/bin/env bash
set -euo pipefail

ROOT="${1:-Call_of_the_void}"

if [[ -e "$ROOT" ]]; then
    echo "ERROR: '$ROOT' already exists."
    exit 1
fi

mkdir -p "$ROOT"
cd "$ROOT"

mkdir -p \
  assets/{enemies/{slime/{textures,sounds},knight/{textures,sounds},bat/{textures,sounds}},environment/{ground/stone_floor/sounds,ground/dirt_floor,structures/{wall,pillar,bridge},interactables/{lever/sounds,chest/sounds,door/sounds},hazards/{spikes,lava},decoration/{torch,chains,rocks,bones}},player/{textures,sounds},ui/{textures,fonts},music,shaders,levels/test} \
  source/{engine/{platform,graphics,audio},game/{player,enemy,environment,combat,ai,movement,world,save,ui},lib} \
  third_party

touch source/main.cpp README.md CMakeLists.txt .gitignore

echo "Created scaffold at: $ROOT"
echo "Next: cd $ROOT && cmake -S . -B build && cmake --build build"
