#!/bin/sh
# Enforce the project coverage gates.
#
# usage: coverage_check.sh <llvm-cov> <profdata> [llvm-cov export options...]
#
# The coverage executables are passed as `-object=<path>` arguments exactly
# like `llvm-cov export` expects them, for example:
#
#   coverage_check.sh llvm-cov c_mini.profdata -object=test_da.out
#
# Thresholds are read from the environment (percentages, default 95):
#   COV_MIN_LINES     overall line coverage
#   COV_MIN_FILES     per-file line coverage
#   COV_MIN_BRANCHES  overall branch coverage
#   COV_MIN_SECTIONS  overall region (section) coverage

set -eu

cov=${1:?missing llvm-cov}
profile=${2:?missing profdata}
shift 2

command -v python3 >/dev/null 2>&1 || {
	printf 'coverage_check: python3 is required\n' >&2
	exit 2
}

json=$(mktemp)
trap 'rm -f "$json"' EXIT HUP INT TERM

# Keep these filters in sync with the HTML report rule in the Makefile.
"$cov" export -instr-profile="$profile"				\
	-ignore-filename-regex='ss/*'					\
	-ignore-filename-regex='tests/*'				\
	-ignore-filename-regex='.*\.h$'					\
	"$@" >"$json"

python3 - "$json"						\
	"${COV_MIN_LINES:-95}"					\
	"${COV_MIN_FILES:-95}"					\
	"${COV_MIN_BRANCHES:-95}"				\
	"${COV_MIN_SECTIONS:-95}" <<'PY'
import json
import os
import sys

path, min_lines, min_files, min_branches, min_sections = sys.argv[1:]
min_lines = float(min_lines)
min_files = float(min_files)
min_branches = float(min_branches)
min_sections = float(min_sections)

with open(path, encoding="utf-8") as stream:
	data = json.load(stream)["data"][0]

totals = data["totals"]


def percent(summary, key):
	return summary.get(key, {}).get("percent", 0.0)


def ok(value, minimum):
	return value + 1e-9 >= minimum


failed = False
print("coverage gate:")
for name, value, minimum in (
	("lines", percent(totals, "lines"), min_lines),
	("branches", percent(totals, "branches"), min_branches),
	("sections", percent(totals, "regions"), min_sections),
):
	status = "ok" if ok(value, minimum) else "FAIL"
	failed |= status == "FAIL"
	print(f"  {name:<10} {value:6.2f}% (minimum {minimum:.2f}%)  {status}")

below = []
checked = 0
for entry in data.get("files", []):
	summary = entry["summary"]["lines"]
	if summary["count"] == 0:
		continue
	checked += 1
	if not ok(summary["percent"], min_files):
		below.append((os.path.relpath(entry["filename"]), summary["percent"]))

if below:
	failed = True
	print(f"  {'files':<10} {len(below)} below minimum {min_files:.2f}%  FAIL")
	for filename, value in sorted(below):
		print(f"    {filename}: {value:.2f}%")
else:
	print(f"  {'files':<10} all {checked} files >= {min_files:.2f}%  ok")

if failed:
	sys.stdout.flush()
	print("coverage gate failed", file=sys.stderr)
	sys.exit(1)
PY
