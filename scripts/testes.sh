#!/usr/bin/env bash
# Suíte inteira de testes do AndroVR (rodar ao fim de cada tarefa e antes de cada versão).
#
#   scripts/testes.sh                 PC + celular (precisa de um aparelho no adb)
#   scripts/testes.sh --sem-aparelho  só os testes do PC (ex.: GitHub Actions)
#
# Etapas: 0) verificações do repositório  1) unitários Kotlin  2) unitários C++ (com imagens de referência)
#         3) instrumentados no celular (com imagens de referência)
# Para escolher o aparelho quando houver mais de um: ANDROID_SERIAL=<serial ou IP:porta>.
set -uo pipefail

raiz="$(cd "$(dirname "$0")/.." && pwd)"
cd "$raiz"
source scripts/lib/resumo-ctest.sh

sem_aparelho=0
for arg in "$@"; do
    case "$arg" in
        --sem-aparelho) sem_aparelho=1 ;;
        -h|--help) sed -n '2,10p' "$0"; exit 0 ;;
        *) echo "opção desconhecida: $arg"; exit 2 ;;
    esac
done

# No Windows, o Gradle precisa do JDK do Android Studio (o Java do sistema é novo demais).
if [[ "${OS:-}" == "Windows_NT" && -z "${JAVA_HOME:-}" ]]; then
    export JAVA_HOME="/c/Program Files/Android/Android Studio1/jbr"
fi

declare -a nomes=() situacoes=()
falhou=0

registrar() {  # nome, código de saída
    nomes+=("$1")
    if [[ "$2" == "0" ]]; then situacoes+=("ok"); else situacoes+=("FALHOU"); falhou=1; fi
}

contar_junit() {  # soma tests/failures/errors dos XMLs JUnit nas pastas informadas
    local t=0 f=0 arq linha
    while IFS= read -r arq; do
        linha="$(grep -o '<testsuite [^>]*>' "$arq" | head -1)"
        t=$((t + $(sed -n 's/.* tests="\([0-9]*\)".*/\1/p' <<<"$linha")))
        f=$((f + $(sed -n 's/.* failures="\([0-9]*\)".*/\1/p' <<<"$linha") + $(sed -n 's/.* errors="\([0-9]*\)".*/\1/p' <<<"$linha")))
    done < <(find "$@" -name 'TEST-*.xml' 2>/dev/null)
    echo "$t testes, $f falhas"
}

etapa() { echo; echo "=== $1 ==="; }

# Limpa resultados antigos para o resumo contar só esta execução.
rm -rf app/build/test-results core/build/test-results \
       app/build/outputs/androidTest-results core/build/outputs/androidTest-results

etapa "0/3 Verificações do repositório"
bash scripts/verificar-repositorio.sh
registrar "Verificações do repositório" $?

etapa "1/3 Unitários Kotlin (PC)"
./gradlew test --console=plain -q --warning-mode=none
codigo=$?
registrar "Unitários Kotlin (PC): $(contar_junit app/build/test-results core/build/test-results)" $codigo

etapa "2/3 Unitários C++ e imagens de referência (PC)"
saida_cpp="$(scripts/testes-cpp.sh 2>&1)"
codigo=$?
echo "$saida_cpp" | grep -E "Failed|Actual|tests passed|tests failed|error" || true
resumo_cpp="$(resumo_ctest <<<"$saida_cpp")"
if [[ -z "$resumo_cpp" ]]; then
    # Sem o resultado do ctest os testes não rodaram: nunca contar como "ok" (BUG-003).
    registrar "Unitários C++ (PC): testes não rodaram" 1
else
    registrar "Unitários C++ (PC): $resumo_cpp" $codigo
fi

if [[ $sem_aparelho == 1 ]]; then
    nomes+=("Instrumentados (celular): --sem-aparelho"); situacoes+=("pulado")
else
    etapa "3/3 Instrumentados (celular)"
    if [[ -n "${ANDROID_SERIAL:-}" ]]; then
        estado="$(adb -s "$ANDROID_SERIAL" get-state 2>/dev/null)"
    else
        estado="$(adb devices | awk 'NR>1 && $2=="device"{print "device"; exit}')"
    fi
    if [[ "$estado" != "device" ]]; then
        echo "Nenhum aparelho autorizado no adb. Conecte o celular ou use --sem-aparelho."
        registrar "Instrumentados (celular): sem aparelho" 1
    else
        ./gradlew connectedDebugAndroidTest --console=plain -q --warning-mode=none
        codigo=$?
        registrar "Instrumentados (celular): $(contar_junit app/build/outputs/androidTest-results core/build/outputs/androidTest-results)" $codigo
    fi
fi

echo
echo "=============== RESUMO ==============="
for i in "${!nomes[@]}"; do
    printf '  %-8s %s\n' "${situacoes[$i]}" "${nomes[$i]}"
done
echo "======================================"
if [[ $falhou == 0 ]]; then
    echo "SUÍTE OK. Antes de uma versão, rodar também docs/testes-manuais.md."
else
    echo "SUÍTE FALHOU."
fi
exit $falhou
