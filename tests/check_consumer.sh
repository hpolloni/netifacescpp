#!/bin/sh
set -eu

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
repo_root=$(CDPATH= cd -- "$script_dir/.." && pwd)

tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT INT TERM HUP

mkdir -p "$tmpdir/include"
cp -R "$repo_root/include/." "$tmpdir/include/"

"${CXX:-c++}" -std=c++14 -Wall -Wextra -Wpedantic -Werror \
    -I "$tmpdir/include" \
    "$repo_root/tests/consumer.cc" \
    -o "$tmpdir/consumer"

"$tmpdir/consumer"
