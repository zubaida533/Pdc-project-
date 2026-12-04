#!/bin/bash
# Compile and run the parallel sort with 2, 4 and 8 threads
g++ -O2 -std=c++17 -pthread parallel_sort.cpp -o parallel_sort || exit 1
./parallel_sort 2 | tee log_2threads.txt
./parallel_sort 4 | tee log_4threads.txt
./parallel_sort 8 | tee log_8threads.txt
