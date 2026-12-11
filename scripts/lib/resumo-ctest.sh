# Lê a saída do ctest (stdin) e escreve "N testes, F falhas"; nada se não achar o resultado.
# O ctest escreve "100% tests passed, 0 tests failed out of 13" (CMake 3.31, Windows) ou
# "100% tests passed out of 13" (versões mais novas, Linux do CI) — BUG-003.
resumo_ctest() {
    local linha total falhas
    linha="$(grep -E 'tests passed.* out of [0-9]+' | tail -1)"
    [[ -z "$linha" ]] && return 0
    total="$(sed -n 's/.* out of \([0-9][0-9]*\).*/\1/p' <<<"$linha")"
    falhas="$(sed -n 's/.* \([0-9][0-9]*\) tests failed.*/\1/p' <<<"$linha")"
    echo "$total testes, ${falhas:-0} falhas"
}
