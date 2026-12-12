#!/usr/bin/env bash

set -euo pipefail

usage() {
	echo "usage: $0 [-m|--mode scan|table|both] <netlist.v|CIRCUIT> [vector.vec]" >&2
	echo "  e.g. $0 circuits/S27.v" >&2
	echo "       $0 S27 -m scan" >&2
	echo "       $0 S27 -m both" >&2
	echo "       $0 circuits/S27.v circuits/S27.vec --mode table" >&2
}

mode=table
positional=()

while [[ $# -gt 0 ]]; do
	case "$1" in
	-m | --mode)
		if [[ $# -lt 2 ]]; then
			echo "missing value for $1" >&2
			usage
			exit 2
		fi
		mode=$2
		shift 2
		;;
	--mode=*)
		mode=${1#*=}
		shift
		;;
	-h | --help)
		usage
		exit 0
		;;
	--)
		shift
		positional+=("$@")
		break
		;;
	-*)
		echo "unknown option: $1" >&2
		usage
		exit 2
		;;
	*)
		positional+=("$1")
		shift
		;;
	esac
done

if [[ ${#positional[@]} -lt 1 || ${#positional[@]} -gt 2 ]]; then
	usage
	exit 2
fi

input=${positional[0]}
vector=${positional[1]:-}

if [[ ! -f $input ]]; then
	if [[ -f "circuits/$input.v" ]]; then
		input="circuits/$input.v"
	elif [[ -f "circuits/$input" ]]; then
		input="circuits/$input"
	else
		echo "input not found: ${positional[0]}" >&2
		exit 1
	fi
fi

if [[ -z $vector ]]; then
	vector="${input%.v}.vec"
fi

if [[ ! -f $vector ]]; then
	echo "vector file not found: $vector" >&2
	exit 1
fi

case "$mode" in
scan | table | both) ;;
*)
	echo "unknown mode: $mode" >&2
	usage
	exit 2
	;;
esac

name=$(basename "$input" .v)
tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT

intermediate="$tmpdir/$name.lev"

echo "==> lab5: $input -> $intermediate"
lab5 "$input" "$intermediate"

echo "==> lab6: $intermediate + $vector ($mode)"
lab6 "$intermediate" "$vector" "$mode"
