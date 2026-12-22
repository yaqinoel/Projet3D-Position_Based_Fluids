#!/bin/sh
set -eu

case ${1:-} in
  debug)
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
    ;;
  
  "" | release)
    # cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DPBF_ENABLE_OPENMP=ON
    ;;
  *)
    echo "Error: Unknown arg '$1', (debug|release)" >&2
    exit 1
    ;;
esac
