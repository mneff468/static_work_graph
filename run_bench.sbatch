#!/bin/bash
#SBATCH --job-name=parbfs
#SBATCH --partition=Centaurus
#SBATCH --output=slurm-%j.out
#SBATCH --error=slurm-%j.err
#SBATCH --time=00:10:00
#SBATCH --cpus-per-task=8
#SBATCH --mem=2G
#SBATCH --chdir=.

set -euo pipefail

echo "Host: $(hostname)"
echo "PWD:  $(pwd)"
echo "Time: $(date)"

make clean
make

START="Tom Hanks"
DEPTH=3

echo "=== SEQ ==="
./level_client_seq "$START" "$DEPTH" | tee seq_out.txt

echo "=== PAR ==="
./level_client "$START" "$DEPTH" | tee par_out.txt

echo "Done."
