#!/bin/sh
set -eu
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
data="$tmp/tasks.tsv"

# Add, edit, mark complete, list. Then rerun and verify persistence.
printf '2\nPhysics\nReview quantum formulas\n2\nC Programming\nPractice arrays\n3\n2\n\nPractice pointers\n4\n1\n1\n0\n' |
    ./studytrack "$data" > "$tmp/first.txt"
grep -F 'Task 1 added.' "$tmp/first.txt"
grep -F 'Task 2 added.' "$tmp/first.txt"
grep -F 'Task updated.' "$tmp/first.txt"
grep -F 'Task completed!' "$tmp/first.txt"
grep -F '1/2 complete (50%)' "$tmp/first.txt"
grep -F 'C Programming | Practice pointers' "$tmp/first.txt"
printf '1\n4\n1\n5\n2\nn\n5\n2\ny\n1\n0\n' |
    ./studytrack "$data" > "$tmp/second.txt"
grep -F '1/2 complete (50%)' "$tmp/second.txt"
grep -F 'Task reopened.' "$tmp/second.txt"
grep -F 'Deletion cancelled.' "$tmp/second.txt"
grep -F 'Task deleted.' "$tmp/second.txt"
grep -F '0/1 complete (0%)' "$tmp/second.txt"

# Invalid choice and long line recover; empty fields are rejected.
{ printf 'abc\n'; printf '%100s\n' ''; printf '2\n\nTask\n1\n0\n'; } |
    ./studytrack "$tmp/empty.tsv" > "$tmp/invalid.txt"
grep -F 'Enter a menu number.' "$tmp/invalid.txt"
grep -F 'Input is too long.' "$tmp/invalid.txt"
grep -F 'must be non-empty' "$tmp/invalid.txt"
grep -F 'No tasks yet.' "$tmp/invalid.txt"
test ! -e "$tmp/empty.tsv"

# Corrupt storage fails safely without replacing the original file.
printf 'bad data\n' > "$tmp/corrupt.tsv"
cp "$tmp/corrupt.tsv" "$tmp/original"
if ./studytrack "$tmp/corrupt.tsv" < /dev/null > "$tmp/corrupt.log" 2>&1; then
    echo 'Expected invalid data to fail' >&2
    exit 1
fi
grep -F 'original file left unchanged' "$tmp/corrupt.log"
cmp "$tmp/corrupt.tsv" "$tmp/original"

echo 'PASS: input validation, CRUD, progress, persistence, and corrupt-file protection.'
