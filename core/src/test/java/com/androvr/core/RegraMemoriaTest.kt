package com.androvr.core

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class RegraMemoriaTest {
    private val gib = 1024L * 1024 * 1024
    private fun gibs(valor: Double) = MemoriaAparelho((valor * gib).toLong())

    @Test
    fun arredondaParaORamNominal() {
        assertEquals(2, gibs(1.8).gbNominais)
        assertEquals(3, gibs(2.7).gbNominais)
        assertEquals(4, gibs(3.6).gbNominais)  // Redmi Note 8 de 4 GB informa uns 3,6–3,7 GiB
        assertEquals(6, gibs(5.4).gbNominais)
        assertEquals(8, gibs(7.4).gbNominais)
    }

    @Test
    fun informarUmPoucoMaisQueONominalNaoSobeDeFaixa() {
        assertEquals(4, gibs(4.0).gbNominais)
        assertEquals(4, gibs(4.03).gbNominais)
    }

    @Test
    fun memoriaMinusculaContaComoUmGb() {
        assertEquals(1, MemoriaAparelho(1).gbNominais)
    }

    @Test(expected = IllegalArgumentException::class)
    fun memoriaZeroEhInvalida() {
        MemoriaAparelho(0)
    }

    @Test
    fun recursoDaBaseLiberadoComTresGb() {
        assertEquals(DecisaoMemoria.LIBERADO, gibs(2.7).decidir(MemoriaAparelho.BASE_GB))
    }

    @Test
    fun recursoDeQuatroGbAvisaComTresGb() {
        assertEquals(DecisaoMemoria.AVISAR, gibs(2.7).decidir(4))
    }

    @Test
    fun recursoDeQuatroGbLiberadoComQuatroOuMais() {
        assertEquals(DecisaoMemoria.LIBERADO, gibs(3.6).decidir(4))
        assertEquals(DecisaoMemoria.LIBERADO, gibs(5.4).decidir(4))
    }

    @Test
    fun abaixoDeTresGbTambemSoAvisa() {
        // Decisão do usuário (2026-12-14): abaixo do mínimo também avisa e deixa decidir.
        assertEquals(DecisaoMemoria.AVISAR, gibs(1.8).decidir(3))
        assertEquals(DecisaoMemoria.AVISAR, gibs(1.8).decidir(4))
    }

    @Test(expected = IllegalArgumentException::class)
    fun recursoNaoPodeExigirMaisDeQuatroGb() {
        gibs(7.4).decidir(5)
    }

    @Test
    fun mensagemDizOQueOAparelhoTem() {
        val m = gibs(2.7).mensagemAviso("Profundidade simulada", 4)
        assertTrue(m.contains("\"Profundidade simulada\""))
        assertTrue(m.contains("4 GB de RAM ou mais"))
        assertTrue(m.contains("este tem 3 GB"))
    }
}
