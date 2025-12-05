#!/bin/bash

set -eux

g++ -O2 main.cpp -DUSE_TSC -o main

echo "stride,size,average_cycles"
for sz in $(seq 8 30); do
    for st in $(seq 5 12); do
        echo -n "$((1 << $st)),$((1 << $sz)),"
        ./main $st $sz 
    done
done