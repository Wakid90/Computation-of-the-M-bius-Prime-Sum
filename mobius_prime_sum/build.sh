#!/usr/bin/env bash
# One-command build for the Mobius-prime-sum artifact.
# Compiles all C++ sources, regenerates Figure 3, and builds the paper PDF.
set -e
cd "$(dirname "$0")"

echo "[1/3] compiling C++ sources..."
mkdir -p bin
for src in code/*.cpp; do
  out="bin/$(basename "${src%.cpp}")"
  g++ -O2 -o "$out" "$src"
  echo "    built $out"
done

echo "[2/3] regenerating Figure 3..."
python3 code/make_gap_fluctuation_figure.py
cp code/gap_fluctuation_decay.pdf paper/ 2>/dev/null || true

echo "[3/3] building the paper..."
cd paper
pdflatex -interaction=nonstopmode Mobius_Prime_Sum.tex >/dev/null
pdflatex -interaction=nonstopmode Mobius_Prime_Sum.tex >/dev/null
echo "    built paper/Mobius_Prime_Sum.pdf"
echo "done."

# To reproduce the exact A/B split through 1e9 (single-threaded, ~3 min):
#   ./bin/compute_AB_split_segmented 1000000000
# Prints S(N), B(N), M(N) at each power of ten. Validate against
# data/AB_split_powers_of_ten.csv (S(1e9) = -17222556100223, B(1e9) = 197372032).
