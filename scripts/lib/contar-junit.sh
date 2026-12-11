# Soma testes e falhas de todos os <testsuite> dos XMLs JUnit nas pastas informadas e escreve
# "N testes, F falhas". Um mesmo XML pode ter vários <testsuite> (BUG-005).
contar_junit() {
    local t=0 f=0 linha
    while IFS= read -r linha; do
        t=$((t + $(sed -n 's/.* tests="\([0-9]*\)".*/\1/p' <<<"$linha")))
        f=$((f + $(sed -n 's/.* failures="\([0-9]*\)".*/\1/p' <<<"$linha")))
        f=$((f + $(sed -n 's/.* errors="\([0-9]*\)".*/\1/p' <<<"$linha")))
    done < <(find "$@" -name 'TEST-*.xml' -exec grep -ohE '<testsuite [^>]*>' {} + 2>/dev/null)
    echo "$t testes, $f falhas"
}
