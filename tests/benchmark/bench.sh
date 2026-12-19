#!/bin/bash
# Compares the lexers of two cookcc-cpp tools: bench.sh <tool a> <tool b> [<input file>...]
# See README.md.
set -euo pipefail
[ $# -ge 2 ] || { echo "usage: bench.sh <tool a> <tool b> [<input file>...]" >&2; exit 2; }
: "${COOKCC_JAR:?set it to the CookCC jar}"
here=$(cd "$(dirname "$0")" && pwd)
a=$1 b=$2
shift 2
read -ra compilers <<< "${CXX:-c++}"
read -ra tables <<< "${TABLES:-full ecs compressed}"
runs=${RUNS:-5}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

build () # <tool> <a or b> <table>
{
	local dir="$work/$2.$3" cxx
	mkdir "$dir"
	"$1" --lexer-table "$3" --keep-grammar -o "$dir/sql_lexer.hpp" "$here/sql.hpp" "-I$dir"
	for cxx in "${compilers[@]}"; do
		"$cxx" -std=c++17 -O2 -w "-I$dir" "-I$here" "$here/bench.cpp" -o "$dir/bench.$(basename "$cxx")"
	done
}

pids=()
for table in "${tables[@]}"; do
	build "$a" a "$table" & pids+=($!)
	build "$b" b "$table" & pids+=($!)
done
for pid in "${pids[@]}"; do wait "$pid"; done

printf '%-12s %-10s %-12s %9s %9s %8s\n' compiler table input 'a (ms)' 'b (ms)' change
for cxx in "${compilers[@]}"; do
	cxx=$(basename "$cxx")
	for table in "${tables[@]}"; do
		for input in short long "$@"; do
			: > "$work/a.txt"; : > "$work/b.txt"
			for ((i = 0; i < runs; ++i)); do
				# alternate the order, so that neither always runs first
				if ((i % 2)); then order="b a"; else order="a b"; fi
				for v in $order; do
					"$work/$v.$table/bench.$cxx" "$input" 2 >> "$work/$v.txt"
				done
			done
			if [ "$(cut -d' ' -f2 "$work/a.txt" "$work/b.txt" | sort -u | wc -l)" != 1 ]; then
				echo "MISMATCH: the lexers found different tokens ($cxx, $table, $input)" >&2
				exit 1
			fi
			ta=$(sort -n "$work/a.txt" | head -1 | cut -d' ' -f1)
			tb=$(sort -n "$work/b.txt" | head -1 | cut -d' ' -f1)
			awk -v c="$cxx" -v t="$table" -v i="$(basename "$input")" -v a="$ta" -v b="$tb" \
				'BEGIN { printf "%-12s %-10s %-12s %9.1f %9.1f %+7.1f%%\n", c, t, i, a / 1000, b / 1000, (b - a) * 100 / a }'
		done
	done
done
