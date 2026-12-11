package com.androvr.core

import org.junit.Assert.assertEquals
import org.junit.Assert.assertSame
import org.junit.Test

class TamanhoTelaTest {
    @Test
    fun retratoViraPaisagem() {
        assertEquals(TamanhoTela(2400, 1080), TamanhoTela(1080, 2400).emPaisagem())
    }

    @Test
    fun paisagemContinuaIgual() {
        val tela = TamanhoTela(2340, 1080)
        assertSame(tela, tela.emPaisagem())
    }

    @Test
    fun telaQuadradaContinuaIgual() {
        assertEquals(TamanhoTela(1000, 1000), TamanhoTela(1000, 1000).emPaisagem())
    }

    @Test(expected = IllegalArgumentException::class)
    fun tamanhoZeroEhRecusado() {
        TamanhoTela(0, 1080)
    }

    @Test(expected = IllegalArgumentException::class)
    fun tamanhoNegativoEhRecusado() {
        TamanhoTela(2400, -1)
    }
}
