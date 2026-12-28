#!/bin/bash
# usage: ./compare.sh name=commit name=commit ...
dir=/tmp/orderbook-versions
rounds=5
rm -rf "$dir"
mkdir -p "$dir"

for arg in "$@"; do
    name=${arg%%=*}
    commit=${arg#*=}
    echo "building $name ($commit)"
    mkdir -p "$dir/$name"
    git archive "$commit" | tar -x -C "$dir/$name" || exit 1
    cmake -S "$dir/$name" -B "$dir/$name/build" -DCMAKE_BUILD_TYPE=Release > /dev/null || exit 1
    cmake --build "$dir/$name/build" --target benchmark > /dev/null || exit 1
done

for ((r = 1; r <= rounds; r++)); do
    echo "round $r of $rounds"
    for arg in "$@"; do
        name=${arg%%=*}
        "$dir/$name/build/benchmark" > "$dir/out.txt"
        grep '^run' "$dir/out.txt" | awk '{print $3}' | sort -n | sed -n 3p >> "$dir/$name.speed"
        grep '^median' "$dir/out.txt" | awk '{print $2}' >> "$dir/$name.median"
        grep '^99th' "$dir/out.txt" | awk '{print $3}' >> "$dir/$name.p99"
        grep '^(total' "$dir/out.txt" | tr -dc '0-9' > "$dir/$name.total"
        sleep 1
    done
done

middle() { sort -n "$1" | sed -n "$(((rounds + 1) / 2))p"; }

echo
printf "%-10s %12s %10s %10s %10s\n" version "million/s" "median ns" "99th ns" total
for arg in "$@"; do
    name=${arg%%=*}
    printf "%-10s %12.1f %10s %10s %10s\n" "$name" "$(middle "$dir/$name.speed")" \
        "$(middle "$dir/$name.median")" "$(middle "$dir/$name.p99")" "$(cat "$dir/$name.total")"
done