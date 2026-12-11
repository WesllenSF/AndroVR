#!/usr/bin/env bash
# Verificações do repositório (rodam na suíte e no CI).
# BUG-002: scripts sem permissão de execução no git quebram o CI no Linux.
set -uo pipefail
cd "$(dirname "$0")/.."

erros=0
while read -r modo arquivo; do
    if [[ "$modo" != "100755" ]]; then
        echo "BUG-002: $arquivo está sem permissão de execução no git (modo $modo)."
        echo "         Corrigir com: git update-index --chmod=+x $arquivo"
        erros=1
    fi
done < <(git ls-files -s gradlew 'scripts/*.sh' | awk '{print $1, $4}')

# BUG-003: o resumo do ctest tem formatos diferentes conforme a versão do CMake.
source scripts/lib/resumo-ctest.sh
confere_resumo() {  # saída do ctest, resumo esperado
    local obtido
    obtido="$(resumo_ctest <<<"$1")"
    if [[ "$obtido" != "$2" ]]; then
        echo "BUG-003: resumo do ctest errado para \"$1\": obtido \"$obtido\", esperado \"$2\""
        erros=1
    fi
}
confere_resumo "100% tests passed, 0 tests failed out of 13" "13 testes, 0 falhas"
confere_resumo "100% tests passed out of 13" "13 testes, 0 falhas"
confere_resumo "85% tests passed, 2 tests failed out of 13" "13 testes, 2 falhas"
confere_resumo "ninja: build stopped: subcommand failed." ""

# BUG-005: um XML JUnit pode ter vários <testsuite>; todos têm que ser somados.
source scripts/lib/contar-junit.sh
pasta_junit="$(mktemp -d)"
cat > "$pasta_junit/TEST-exemplo.xml" <<'XML'
<testsuites>
<testsuite name="A" tests="1" failures="0" errors="0" skipped="0">
</testsuite>
<testsuite name="B" tests="4" failures="1" errors="1" skipped="0">
</testsuite>
</testsuites>
XML
obtido="$(contar_junit "$pasta_junit")"
rm -rf "$pasta_junit"
if [[ "$obtido" != "5 testes, 2 falhas" ]]; then
    echo "BUG-005: contagem JUnit errada: obtido \"$obtido\", esperado \"5 testes, 2 falhas\""
    erros=1
fi

[[ $erros == 0 ]] && echo "Repositório ok (scripts executáveis, resumo do ctest, contagem JUnit)."
exit $erros
