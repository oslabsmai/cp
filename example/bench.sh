#!/bin/sh
# Замеры при разной паузе сервера между пустыми проходами (-i, мкс):
# меньше пауза — меньше задержка, но больше загрузка процессора.
BUILD=${1:-build}
MAP=/tmp/delaymsg_bench.mm
for idle in 0 50 500 2000; do
    DATA=$BUILD/bench.db
    rm -f "$DATA" "$DATA-wal" "$DATA-shm"
    echo "===== пауза сервера: $idle мкс"
    "$BUILD/server" -p "$MAP" -s "$DATA" -i "$idle" > "$BUILD/bench_server.log" 2>&1 &
    sleep 0.3
    "$BUILD/bench" -p "$MAP" -n 2000
    sleep 1          # простой: видно, сколько ест сервер без работы
    kill -INT $!
    wait $! 2>/dev/null
    grep 'Время работы' "$BUILD/bench_server.log"
    rm -f "$DATA" "$DATA-wal" "$DATA-shm"
done
