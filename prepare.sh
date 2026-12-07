#!/bin/sh
set -eu

case ${1:-} in
  debug)
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
    ;;
  
  "" | release)
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    ;;
  *)
    echo "Error: Unknown arg '$1'" >&2
    exit 1esac
    ;;
esac
