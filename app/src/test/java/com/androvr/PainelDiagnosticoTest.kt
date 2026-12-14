package com.androvr

import org.junit.Assert.assertEquals
import org.junit.Test

class PainelDiagnosticoTest {
    private val completo = DadosDiagnostico(
        qps = 60.0, piorQuadroMs = 20.14, temperaturaBateriaC = 32.1, estadoTermico = 0,
        bateriaPorcento = 85, carregando = false, memoriaAppMb = 180, memoriaLivreMb = 2150,
        memoriaTotalGb = 6,
    )

    @Test
    fun tresLinhasComTodasAsMedidas() {
        assertEquals(
            "60 qps | quadro médio 16.7 ms | pior 20.1 ms\n" +
                "temperatura 32.1 °C (normal) | bateria 85%\n" +
                "memória: app 180 MB | livre 2.1 de 6 GB",
            PainelDiagnostico.texto(completo),
        )
    }

    @Test
    fun carregandoAparece() {
        val linhas = PainelDiagnostico.texto(completo.copy(carregando = true)).lines()
        assertEquals("temperatura 32.1 °C (normal) | bateria 85% carregando", linhas[1])
    }

    @Test
    fun semQuadrosAindaNaoDivideporZero() {
        val linhas = PainelDiagnostico.texto(completo.copy(qps = 0.0)).lines()
        assertEquals("0 qps | quadro médio — | pior 20.1 ms", linhas[0])
    }

    @Test
    fun oQueOAparelhoNaoInformaViraTraco() {
        val d = completo.copy(
            temperaturaBateriaC = null, estadoTermico = null, bateriaPorcento = null, memoriaAppMb = null,
        )
        val linhas = PainelDiagnostico.texto(d).lines()
        assertEquals("temperatura — | bateria —", linhas[1])
        assertEquals("memória: app — | livre 2.1 de 6 GB", linhas[2])
    }

    @Test
    fun estadosTermicos() {
        assertEquals("normal", PainelDiagnostico.nomeEstadoTermico(0))
        assertEquals("quente", PainelDiagnostico.nomeEstadoTermico(2))
        assertEquals("desligando", PainelDiagnostico.nomeEstadoTermico(6))
        assertEquals("desconhecido", PainelDiagnostico.nomeEstadoTermico(42))
    }

    @Test
    fun linhaDoControle() {
        val c = EstadoControle()
        assertEquals(
            "controle: Gamepad | nenhum botão | esq +0.00 +0.00 | dir +0.00 +0.00",
            PainelDiagnostico.linhaControle("Gamepad", c),
        )
        c.tecla(android.view.KeyEvent.KEYCODE_BUTTON_Y, true)
        c.tecla(android.view.KeyEvent.KEYCODE_BUTTON_A, true)
        c.eixos { if (it == android.view.MotionEvent.AXIS_X) 1f else 0f }
        assertEquals(
            "controle: Gamepad | a y | esq +1.00 +0.00 | dir +0.00 +0.00",
            PainelDiagnostico.linhaControle("Gamepad", c),
        )
    }
}
