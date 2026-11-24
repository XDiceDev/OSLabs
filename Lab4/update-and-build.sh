#!/bin/sh
set -eu
cd "$(dirname "$0")"

git pull --ff-only

cmake -S simulator -B simulator/build -G "Unix Makefiles"
cmake --build simulator/build

cmake -S logger -B logger/build -G "Unix Makefiles"
cmake --build logger/build