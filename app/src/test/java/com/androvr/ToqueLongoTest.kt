package com.androvr

import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class ToqueLongoTest {
    @Test
    fun disparaAoCompletarODuracao() {
        val t = ToqueLongo(1000)
        t.pressionar(5000)
        assertFalse(t.verificar(5999))
        assertTrue(t.verificar(6000))
    }

    @Test
    fun disparaUmaVezSoPorToque() {
        val t = ToqueLongo(1000)
        t.pressionar(0)
        assertTrue(t.verificar(1000))
        assertFalse(t.verificar(1500))
        assertFalse(t.verificar(5000))
    }

    @Test
    fun soltarAntesNaoDispara() {
        val t = ToqueLongo(1000)
        t.pressionar(0)
        t.soltar()
        assertFalse(t.verificar(2000))
    }

    @Test
    fun semToqueNaoDispara() {
        assertFalse(ToqueLongo(1000).verificar(10_000))
    }

    @Test
    fun novoToqueDepoisDeSoltarDisparaDeNovo() {
        val t = ToqueLongo(1000)
        t.pressionar(0)
        assertTrue(t.verificar(1000))
        t.soltar()
        t.pressionar(3000)
        assertFalse(t.verificar(3500))
        assertTrue(t.verificar(4000))
    }

    @Test
    fun toqueCurtoSeguidoDeOutroContaDoComeco() {
        val t = ToqueLongo(1000)
        t.pressionar(0)
        t.soltar()
        t.pressionar(800)
        assertFalse("contou o tempo do toque anterior", t.verificar(1200))
        assertTrue(t.verificar(1800))
    }
}
