package com.androvr

import android.view.KeyEvent
import android.view.MotionEvent
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class EstadoControleTest {
    private fun eixos(vararg valores: Pair<Int, Float>): (Int) -> Float {
        val mapa = valores.toMap()
        return { mapa[it] ?: 0f }
    }

    @Test
    fun apertarESoltarUmBotao() {
        val c = EstadoControle()
        assertTrue(c.tecla(KeyEvent.KEYCODE_BUTTON_A, true))
        assertTrue(c.apertado(BotaoControle.A))
        c.tecla(KeyEvent.KEYCODE_BUTTON_A, false)
        assertFalse(c.apertado(BotaoControle.A))
    }

    @Test
    fun teclaQueNaoEhDoControleNaoEhTratada() {
        val c = EstadoControle()
        assertFalse(c.tecla(KeyEvent.KEYCODE_VOLUME_UP, true))
        assertTrue(c.pressionados.isEmpty())
    }

    @Test
    fun botaoBEhTratado() {
        // Sem tratar o B, o Android o transforma em "voltar" e fecha o app.
        assertTrue(EstadoControle().tecla(KeyEvent.KEYCODE_BUTTON_B, true))
    }

    @Test
    fun todosOsBotoesTemCodigo() {
        val codigos = listOf(
            KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_BUTTON_B, KeyEvent.KEYCODE_BUTTON_X,
            KeyEvent.KEYCODE_BUTTON_Y, KeyEvent.KEYCODE_BUTTON_L1, KeyEvent.KEYCODE_BUTTON_R1,
            KeyEvent.KEYCODE_BUTTON_L2, KeyEvent.KEYCODE_BUTTON_R2, KeyEvent.KEYCODE_BUTTON_THUMBL,
            KeyEvent.KEYCODE_BUTTON_THUMBR, KeyEvent.KEYCODE_BUTTON_START,
            KeyEvent.KEYCODE_BUTTON_SELECT, KeyEvent.KEYCODE_BUTTON_MODE, KeyEvent.KEYCODE_DPAD_UP,
            KeyEvent.KEYCODE_DPAD_DOWN, KeyEvent.KEYCODE_DPAD_LEFT, KeyEvent.KEYCODE_DPAD_RIGHT,
        )
        assertEquals(
            BotaoControle.entries.toSet(),
            codigos.mapNotNull { EstadoControle.botaoDaTecla(it) }.toSet(),
        )
    }

    @Test
    fun analogicoParadoNaZonaMortaEhZero() {
        val c = EstadoControle(zonaMorta = 0.15f)
        c.eixos(eixos(MotionEvent.AXIS_X to 0.1f, MotionEvent.AXIS_Y to -0.08f))
        assertEquals(Analogico(), c.esquerdo)
    }

    @Test
    fun analogicoNoFimVaiAteUm() {
        val c = EstadoControle(zonaMorta = 0.15f)
        c.eixos(eixos(MotionEvent.AXIS_X to 1f))
        assertEquals(1f, c.esquerdo.x, 1e-5f)
        assertEquals(0f, c.esquerdo.y, 1e-5f)
    }

    @Test
    fun zonaMortaReescalaSemSalto() {
        val c = EstadoControle(zonaMorta = 0.2f)
        c.eixos(eixos(MotionEvent.AXIS_Z to 0.6f))  // analógico direito, metade do caminho útil
        assertEquals(0.5f, c.direito.x, 1e-5f)
        c.eixos(eixos(MotionEvent.AXIS_RZ to -0.21f))  // logo acima da zona morta: perto de zero
        assertEquals(-0.0125f, c.direito.y, 1e-4f)
    }

    @Test
    fun diagonalNaoPassaDeUm() {
        val c = EstadoControle()
        c.eixos(eixos(MotionEvent.AXIS_X to 1f, MotionEvent.AXIS_Y to 1f))
        val raio = kotlin.math.sqrt(c.esquerdo.x * c.esquerdo.x + c.esquerdo.y * c.esquerdo.y)
        assertEquals(1f, raio, 1e-5f)
    }

    @Test
    fun chapeuViraSetas() {
        val c = EstadoControle()
        c.eixos(eixos(MotionEvent.AXIS_HAT_X to -1f, MotionEvent.AXIS_HAT_Y to 1f))
        assertEquals(setOf(BotaoControle.ESQUERDA, BotaoControle.BAIXO), c.pressionados)
        c.eixos(eixos())
        assertTrue(c.pressionados.isEmpty())
    }

    @Test
    fun gatilhoAnalogicoViraBotaoNaMetade() {
        val c = EstadoControle()
        c.eixos(eixos(MotionEvent.AXIS_RTRIGGER to 0.4f))
        assertFalse(c.apertado(BotaoControle.R2))
        assertEquals(0.4f, c.gatilhoDir, 1e-6f)
        c.eixos(eixos(MotionEvent.AXIS_GAS to 0.8f))  // outro controle usa o eixo "acelerador"
        assertTrue(c.apertado(BotaoControle.R2))
    }

    @Test
    fun setaPorTeclaEPorChapeuSaoOMesmoBotao() {
        val c = EstadoControle()
        val mudancas = mutableListOf<Pair<BotaoControle, Boolean>>()
        c.aoMudarBotao = { b, apertou -> mudancas += b to apertou }
        c.tecla(KeyEvent.KEYCODE_DPAD_UP, true)
        c.eixos(eixos(MotionEvent.AXIS_HAT_Y to -1f))  // mesmo botão: não avisa de novo
        c.tecla(KeyEvent.KEYCODE_DPAD_UP, false)        // ainda apertado pelo chapéu
        assertTrue(c.apertado(BotaoControle.CIMA))
        c.eixos(eixos())
        assertEquals(listOf(BotaoControle.CIMA to true, BotaoControle.CIMA to false), mudancas)
    }

    @Test
    fun soltarTudoAvisaCadaBotao() {
        val c = EstadoControle()
        c.tecla(KeyEvent.KEYCODE_BUTTON_A, true)
        c.eixos(eixos(MotionEvent.AXIS_X to 1f))
        val soltos = mutableListOf<BotaoControle>()
        c.aoMudarBotao = { b, apertou -> if (!apertou) soltos += b }
        c.soltarTudo()
        assertEquals(listOf(BotaoControle.A), soltos)
        assertEquals(Analogico(), c.esquerdo)
    }
}
