#!/bin/sh
# Демонстрация: отложенные сообщения доходят после выхода автора,
# ждут офлайн-адресата и переживают перезапуск сервера.
BUILD=${1:-build}
MAP=/tmp/delaymsg_demo.mm
DATA=$BUILD/demo.db
rm -f "$DATA" "$DATA-wal" "$DATA-shm"

# Префикс без буферизации, чтобы строки шли в порядке появления.
tag() { while IFS= read -r line; do printf '%s %s\n' "$1" "$line"; done; }
server() { "$BUILD/server" -p "$MAP" -s "$DATA" 2>&1 | tag "    [сервер]" & }
client() { "$BUILD/client" -p "$MAP" "$1" 2>&1 | tag "[$1]"; }
stop_server() { pkill -INT -f "$BUILD/server -p $MAP"; sleep 0.3; }

server
sleep 0.3

echo "== 1. bob и carol регистрируются; carol уходит"
(echo exit) | client carol
(sleep 4; echo exit) | client bob &
BOB=$!
sleep 0.2

echo "== 2. alice планирует сообщения и сразу выходит"
(
    echo "later 2 bob привет через 2 секунды"
    echo "later 3 carol carol сейчас не в сети"
    echo "later 3 me напоминание себе"
    echo "list"
    echo "send nobody проверка ошибки"
    echo exit
) | client alice
echo "-- alice вышла, ждём срока"
sleep 3.5

echo "== 3. alice и carol входят: сообщения ждали их в ящиках"
(echo exit) | client alice
(echo exit) | client carol
wait $BOB  # bob выходит сам через 4 с

echo "== 4. перезапуск сервера: расписание хранится в SQLite ($DATA)"
(echo "later 2 bob пережило перезапуск сервера"; echo exit) | client alice
stop_server
server
sleep 2.5
(echo exit) | client bob
stop_server
rm -f "$DATA" "$DATA-wal" "$DATA-shm"
