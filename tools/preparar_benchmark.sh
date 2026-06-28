#!/usr/bin/env bash
# Prepara o sistema para benchmark reproducivel (nao mata Cursor/plasma).
set -euo pipefail

PROJECT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$PROJECT"

echo "== Preparacao para benchmark =="
echo "Projeto: $PROJECT"
echo "Nucleos: $(nproc)"
echo "RAM livre: $(free -h | awk '/Mem:/ {print $7}')"
echo "Governor CPU: $(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor 2>/dev/null || echo N/A)"
echo

# Encerra execucoes antigas do monitor
if pgrep -x monitor >/dev/null 2>&1; then
    echo "Encerrando processos 'monitor' antigos..."
    pkill -x monitor || true
    sleep 1
fi

# Sincroniza disco
sync

# Opcional: limpar page cache (precisa sudo — descomente se quiser)
# echo "Limpando page cache (sudo)..."
# sudo sh -c 'echo 3 > /proc/sys/vm/drop_caches'

# Opcional: CPU em performance (precisa sudo — descomente se quiser)
# if [ -f /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor ]; then
#     echo "Ajustando governor para performance (sudo)..."
#     for g in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do
#         echo performance | sudo tee "$g" >/dev/null
#     done
# fi

echo
echo "Compilando..."
make clean && make

mkdir -p tools/benchmark

echo
echo "Preparacao concluida. Rode o benchmark:"
echo
echo "  python3 tools/benchmark.py \\"
echo "    --runs 100 \\"
echo "    --warmup 3 \\"
echo "    --quiet \\"
echo "    --log-file tools/benchmark/benchmark_100.log \\"
echo "    --json-out tools/benchmark/benchmark_100.json"
echo
echo "Depois:"
echo "  python3 tools/gerar_graficos.py --json tools/benchmark/benchmark_100.json \\"
echo "    --threads-json tools/benchmark/threads.json"
