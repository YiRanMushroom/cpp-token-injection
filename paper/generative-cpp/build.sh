#!/bin/sh
# Builds generative-cpp.pdf with TeX Live (pdflatex + latexmk).
# Linux/WSL:  sh build.sh
# Windows:    wsl -d Ubuntu-24.04 -- sh build.sh   (run from this directory)
set -e
cd "$(dirname "$0")"
latexmk -pdf -interaction=nonstopmode -halt-on-error -outdir=build generative-cpp.tex
cp build/generative-cpp.pdf generative-cpp.pdf
