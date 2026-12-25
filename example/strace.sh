#!/bin/sh
# Трассировка сервера и клиента alice (только Linux): alice отправляет
# сообщение сейчас и отложенное через 2 секунды, bob их получает.
# Итог: $BUILD/trace_server.log и $BUILD/trace_client.log.
BUILD=${1:-build}
MAP=/tmp/delaymsg_strace.mm
DATA=/tmp/delaymsg_strace.db
rm -f "$DATA" "$DATA-wal" "$DATA-shm"

strace -f -tt -s 60 -o "$BUILD/trace_server.log" \
    "$BUILD/server" -p "$MAP" -s "$DATA" &
sleep 1.5
(sleep 5; echo exit) | "$BUILD/client" -p "$MAP" bob &
sleep 1
(echo "later 2 bob hello"; echo "send bob hi"; sleep 0.5; echo exit) |
    strace -f -tt -s 60 -o "$BUILD/trace_client.log" "$BUILD/client" -p "$MAP" alice
sleep 4
pkill -INT -f "^$BUILD/server -p $MAP"
sleep 1
rm -f "$DATA" "$DATA-wal" "$DATA-shm"

for name in server client; do
    echo "--- $name: число вызовов ---"
    grep -v resumed "$BUILD/trace_$name.log" | awk '{print $3}' | cut -d'(' -f1 |
        grep '^[a-z]' | sort | uniq -c | sort -rn | head -8
done
