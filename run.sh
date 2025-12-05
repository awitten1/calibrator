#!/bin/bash

set -eux

if [ $1 = "t" ]; then
    ./run_experiments.sh 1> results.csv
fi

gnuplot <<EOF
set terminal dumb
plot sin(x)
EOF