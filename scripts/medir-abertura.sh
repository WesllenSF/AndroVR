#!/usr/bin/env bash
# Tarefa 0.5.4: tempo de abertura do app até a cena VR (meta: < 3 s), com o app fechado antes
# de cada abertura (abertura "a frio"). Mede N vezes e usa a mediana.
#
# Uso: scripts/medir-abertura.sh [vezes]   (padrão: 5; com mais de um aparelho, ANDROID_SERIAL)
# Precisa do app instalado e da tela desbloqueada. Sai com erro se a mediana passar da meta.
set -u

vezes="${1:-5}"
meta_ms=3000
pacote=com.androvr

if ! command -v adb >/dev/null 2>&1; then
    export PATH="$LOCALAPPDATA/Android/Sdk/platform-tools:$PATH"
fi

tempos=()
for ((i = 1; i <= vezes; i++)); do
    adb shell am force-stop "$pacote"
    adb shell am start -n "$pacote/.MainActivity" >/dev/null
    ms=""
    # O app grava a linha até meio segundo depois do primeiro quadro; espera até 10 s. Só lê as
    # linhas do processo novo (pelo número dele): limpar o log às vezes falha e sobraria a linha
    # de uma abertura anterior.
    for ((t = 0; t < 40; t++)); do
        pid="$(adb shell pidof "$pacote" 2>/dev/null | tr -d '\r')"
        if [[ -n "$pid" ]]; then
            ms="$(adb logcat -d --pid="$pid" -s AndroVR-Abertura 2>/dev/null | sed -n 's/.*abertura até a cena: \([0-9]*\) ms.*/\1/p' | head -1)"
            [[ -n "$ms" ]] && break
        fi
        sleep 0.25
    done
    if [[ -z "$ms" ]]; then
        echo "abertura $i: o app não informou o tempo em 10 s (tela bloqueada? app instalado?)"
        exit 1
    fi
    echo "abertura $i: $ms ms"
    tempos+=("$ms")
done

mediana="$(printf '%s\n' "${tempos[@]}" | sort -n | awk '{v[NR]=$1} END {print v[int((NR+1)/2)]}')"
echo "mediana: $mediana ms (meta: < $meta_ms ms)"
[[ "$mediana" -lt "$meta_ms" ]]
