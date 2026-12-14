package com.androvr

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class RequisitosMinimosTest {
    private val ok = RequisitosMinimos(versaoSdk = 26, versaoGlEs = 0x00030000, temGiroscopio = true)

    @Test
    fun aparelhoMinimoAtendeATudo() {
        assertTrue(ok.faltas().isEmpty())
    }

    @Test
    fun aparelhoMelhorQueOMinimoAtendeATudo() {
        assertTrue(RequisitosMinimos(34, 0x00030002, true).faltas().isEmpty())
    }

    @Test
    fun semGiroscopio() {
        val f = ok.copy(temGiroscopio = false).faltas()
        assertEquals(1, f.size)
        assertTrue(f[0].startsWith("giroscópio"))
    }

    @Test
    fun openGlEs2MostraAVersaoDoAparelho() {
        val f = ok.copy(versaoGlEs = 0x00020000).faltas()
        assertEquals(listOf("OpenGL ES 3.0 (este aparelho tem 2.0)"), f)
    }

    @Test
    fun androidAntigo() {
        assertEquals(listOf("Android 8.0 ou mais novo"), ok.copy(versaoSdk = 25).faltas())
    }

    @Test
    fun listaTodasAsFaltasNaOrdem() {
        val f = RequisitosMinimos(25, 0x00020000, false).faltas()
        assertEquals(3, f.size)
        assertTrue(f[0].startsWith("Android"))
        assertTrue(f[1].startsWith("OpenGL"))
        assertTrue(f[2].startsWith("giroscópio"))
    }

    @Test
    fun mensagemListaCadaFalta() {
        val m = RequisitosMinimos.mensagem(listOf("a", "b"))
        assertTrue(m.contains("• a\n• b"))
        assertTrue(m.contains("continuar"))
    }
}
