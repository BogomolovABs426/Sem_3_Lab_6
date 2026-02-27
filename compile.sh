#!/bin/bash

echo "Компиляция программы магазина мебели"

# Установите зависимости
sudo apt-get update
sudo apt-get install -y libpq-dev g++

# Найдем путь к libpq-fe.h
PQ_PATH=$(find /usr -name "libpq-fe.h" 2>/dev/null | head -1)
if [ -n "$PQ_PATH" ]; then
    INCLUDE_DIR=$(dirname "$PQ_PATH")
    echo "Найден libpq-fe.h в: $INCLUDE_DIR"
    g++ -o furniture_store main.cpp -lpq -I"$INCLUDE_DIR" -std=c++11 -Wall -Wextra
else
    echo "libpq-fe.h не найден, пробуем стандартную компиляцию"
    g++ -o furniture_store main.cpp -lpq -std=c++11 -Wall -Wextra
fi

if [ $? -eq 0 ]; then
    echo "Компиляция успешна!"
    echo "Запуск программы: ./furniture_store"
else
    echo "Ошибка компиляции"
    exit 1
fi
