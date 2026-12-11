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

[[ $erros == 0 ]] && echo "Repositório ok (scripts executáveis, resumo do ctest)."
exit $erros
