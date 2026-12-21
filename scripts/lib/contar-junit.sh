# Soma testes e falhas de todos os <testsuite> dos XMLs JUnit nas pastas informadas e escreve
# "N testes, F falhas" (e ", P pulados" quando houver; ex.: testes que não rodam no emulador).
# Um mesmo XML pode ter vários <testsuite> (BUG-005).
contar_junit() {
    local t=0 f=0 p=0 linha
    while IFS= read -r linha; do
        t=$((t + $(sed -n 's/.* tests="\([0-9]*\)".*/\1/p' <<<"$linha")))
        f=$((f + $(sed -n 's/.* failures="\([0-9]*\)".*/\1/p' <<<"$linha")))
        f=$((f + $(sed -n 's/.* errors="\([0-9]*\)".*/\1/p' <<<"$linha")))
        local pulados; pulados="$(sed -n 's/.* skipped="\([0-9]*\)".*/\1/p' <<<"$linha")"
        p=$((p + ${pulados:-0}))
    done < <(find "$@" -name 'TEST-*.xml' -exec grep -ohE '<testsuite [^>]*>' {} + 2>/dev/null)
    if ((p > 0)); then echo "$t testes, $f falhas, $p pulados"; else echo "$t testes, $f falhas"; fi
}
