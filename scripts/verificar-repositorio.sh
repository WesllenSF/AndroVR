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

[[ $erros == 0 ]] && echo "Repositório ok (scripts executáveis)."
exit $erros
