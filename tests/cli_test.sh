#!/usr/bin/env bash
set -e

BIN=${1:-./miniflow}

$BIN check data/jobs_small.txt >/dev/null
$BIN run data/jobs_small.txt --workers 1 >/dev/null
$BIN run data/jobs_small.txt --workers 4 >/dev/null
$BIN run data/jobs_priority.txt --workers 1 --priority >/dev/null
$BIN run data/jobs_small.txt --workers 2 --dry-run >/dev/null
$BIN run data/jobs_priority.txt --workers 1 --json >/dev/null

# 这条要返回 2，所以 `|| test $? -eq 2`
$BIN run data/jobs_timeout.txt --workers 2 --timeout 50 >/dev/null || test $? -eq 2

echo "cli OK"