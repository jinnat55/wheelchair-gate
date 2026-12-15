#!/bin/sh
# Linux/WSL: source your SDP env first, e.g.  source ~/qnx800/qnxsdp-env.sh
set -e
cd "$(dirname "$0")/../qnx"
command -v qcc >/dev/null || { echo "qcc not found - source qnxsdp-env.sh first"; exit 1; }
make clean && make
ls -l bin
