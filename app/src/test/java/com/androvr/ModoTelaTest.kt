package com.androvr

import org.junit.Assert.assertEquals
import org.junit.Test

class ModoTelaTest {
    // Modos do Galaxy S20 FE: a mesma resolução em 120 e 60 Hz.
    private val m120 = ModoTela(1, 1080, 2400, 120.00001f)
    private val m60 = ModoTela(2, 1080, 2400, 60.000004f)

    @Test
    fun telaDe120HzVaiPara60() {
        assertEquals(m60, ModoTela.escolher(listOf(m120, m60), atual = m120))
    }

    @Test
    fun jaEm60Fica() {
        assertEquals(m60, ModoTela.escolher(listOf(m120, m60), atual = m60))
    }

    @Test
    fun soUmModoFicaNele() {
        val unico = ModoTela(1, 1080, 2340, 60f)
        assertEquals(unico, ModoTela.escolher(listOf(unico), atual = unico))
    }

    @Test
    fun naoTrocaDeResolucaoParaChegarEm60() {
        val grande120 = ModoTela(1, 1440, 3200, 120f)
        val pequena60 = ModoTela(2, 1080, 2400, 60f)
        assertEquals(grande120, ModoTela.escolher(listOf(grande120, pequena60), atual = grande120))
    }

    @Test
    fun semModo60EscolheOMaisPerto() {
        val m90 = ModoTela(1, 1080, 2400, 90f)
        val m144 = ModoTela(2, 1080, 2400, 144f)
        assertEquals(m90, ModoTela.escolher(listOf(m144, m90), atual = m144))
    }
}
