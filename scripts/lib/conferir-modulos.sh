# Confere que cada pasta de resultados JUnit informada tem pelo menos um teste.
# Escreve o nome de cada pasta sem testes e retorna 1 se houver alguma (BUG-008: um APK de
# teste que não instala deixa o módulo sem resultado, mas o Gradle termina com código 0).
# Precisa de contar_junit (scripts/lib/contar-junit.sh).
conferir_modulos() {
    local pasta vazias=0
    for pasta in "$@"; do
        if [[ "$(contar_junit "$pasta")" == "0 testes,"* ]]; then
            echo "$pasta"
            vazias=1
        fi
    done
    return $vazias
}
