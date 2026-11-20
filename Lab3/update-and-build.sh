#!/bin/sh
set -eu
cd "$(dirname "$0")"

git pull --ff-only

cmake -S . -B build -G "Unix Makefiles"
cmake --build build