package com.androvr.core

/** Tamanho de uma tela em pixels. */
data class TamanhoTela(val largura: Int, val altura: Int) {
    init {
        require(largura > 0 && altura > 0) { "tamanho de tela inválido: $largura x $altura" }
    }

    /** O mesmo tamanho com o lado maior na largura, como a tela fica dentro do óculos. */
    fun emPaisagem(): TamanhoTela =
        if (largura >= altura) this else TamanhoTela(largura = altura, altura = largura)
}
