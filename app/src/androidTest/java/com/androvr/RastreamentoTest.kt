package com.androvr

import android.os.SystemClock
import android.view.MotionEvent
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import com.androvr.core.InfoRenderizador
import com.androvr.core.Renderizador
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith
import kotlin.math.abs
import kotlin.math.atan2
import kotlin.math.sqrt

/**
 * Tarefa 0.4.5: rastreamento 3DoF com o rastreador do Cardboard e recentralizar segurando o
 * toque na tela por 1 s. Com o celular parado na bancada, não dá para conferir o movimento
 * (isso fica no teste manual com o óculos): aqui se confere que o rastreador está ligado e
 * entrega uma orientação válida, e que recentralizar funciona.
 */
@RunWith(AndroidJUnit4::class)
class RastreamentoTest {
    @get:Rule
    val emulador = RegraEmulador()

    private fun comAtividade(bloco: (MainActivity, Renderizador) -> Unit) {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            lateinit var atividade: MainActivity
            cenario.onActivity { atividade = it }
            esperarTelaDeitada(atividade.renderizador)
            bloco(atividade, atividade.renderizador)
        }
    }

    private fun esperar(r: Renderizador, limiteMs: Long = 3000, condicao: (InfoRenderizador) -> Boolean): InfoRenderizador {
        val fim = System.currentTimeMillis() + limiteMs
        var info = r.info()
        while (!condicao(info) && System.currentTimeMillis() < fim) {
            Thread.sleep(50)
            info = r.info()
        }
        return info
    }

    private fun norma(q: DoubleArray) = sqrt(q.sumOf { it * it })

    /** Mesma conta de guinadaDaVisao (nucleo/pose_cabeca): null olhando reto para cima/baixo. */
    private fun guinadaGraus(q: DoubleArray): Double? {
        val (x, y, z, w) = q
        val fx = -(2 * (x * z - w * y))
        val fz = -(1 - 2 * (x * x + y * y))
        if (sqrt(fx * fx + fz * fz) < 0.1) return null
        return Math.toDegrees(atan2(-fx, -fz))
    }

    @Test
    fun rastreadorLigaAoAbrirComOrientacaoValida() = comAtividade { _, r ->
        val info = esperar(r) { it.rastreamentoAtivo }
        assertTrue("rastreamento não ligou", info.rastreamentoAtivo)
        assertEquals("quatérnio sem norma 1", 1.0, norma(info.orientacao), 0.01)
    }

    @Test
    fun desligarORastreamentoDeixaACabecaParada() = comAtividade { _, r ->
        esperar(r) { it.rastreamentoAtivo }
        r.definirRastreamento(false)
        try {
            val parado = esperar(r) { !it.rastreamentoAtivo }
            assertFalse("continuou rastreando", parado.rastreamentoAtivo)
        } finally {
            r.definirRastreamento(true)
        }
        assertTrue("não voltou a rastrear", esperar(r) { it.rastreamentoAtivo }.rastreamentoAtivo)
    }

    /**
     * Quanto a cabeça está tombada de lado, em graus: a componente vertical do lado direito da
     * cabeça (primeira linha da rotação mundo → cabeça).
     */
    private fun tombamentoGraus(q: DoubleArray): Double {
        val (x, y, z, w) = q
        return Math.toDegrees(kotlin.math.asin((2 * (x * y - w * z)).coerceIn(-1.0, 1.0)))
    }

    @Test
    fun recentralizarDeixaAGuinadaEmZero() = comAtividade { _, r ->
        esperar(r) { it.rastreamentoAtivo }
        r.recentralizar()
        Thread.sleep(500)  // alguns quadros com a fusão já reiniciada
        val info = r.info()
        assertTrue(info.rastreamentoAtivo)
        assertEquals("quatérnio sem norma 1", 1.0, norma(info.orientacao), 0.01)
        val guinada = guinadaGraus(info.orientacao)
        assumeTrue("celular deitado: a guinada não tem sentido olhando para baixo", guinada != null)
        // Celular em pé na vertical = cabeça tombada 90° de lado: o recentralizar do Cardboard
        // não acerta a frente nessa posição, que não acontece com o óculos no rosto.
        val tombamento = tombamentoGraus(info.orientacao)
        assumeTrue("celular em pé na vertical (cabeça tombada ${tombamento.toInt()}°)", abs(tombamento) < 30)
        assertTrue("guinada depois de recentralizar: $guinada° (tombamento ${tombamento.toInt()}°)", abs(guinada!!) < 5)
    }

    private fun tocar(atividade: MainActivity, duracaoMs: Long) {
        val instrumentacao = InstrumentationRegistry.getInstrumentation()
        val superficie = atividade.findViewById<android.view.View>(R.id.superficie_vr)
        val pos = IntArray(2).also { superficie.getLocationOnScreen(it) }
        val x = pos[0] + superficie.width / 2f
        val y = pos[1] + superficie.height / 2f
        val inicio = SystemClock.uptimeMillis()
        instrumentacao.sendPointerSync(MotionEvent.obtain(inicio, inicio, MotionEvent.ACTION_DOWN, x, y, 0))
        Thread.sleep(duracaoMs)
        val fim = SystemClock.uptimeMillis()
        instrumentacao.sendPointerSync(MotionEvent.obtain(inicio, fim, MotionEvent.ACTION_UP, x, y, 0))
        instrumentacao.waitForIdleSync()
    }

    @Test
    @PularNoEmulador("eventos injetados não chegam ao app no emulador")
    fun segurarOToqueUmSegundoRecentraliza() = comAtividade { atividade, r ->
        esperar(r) { it.rastreamentoAtivo }
        val antes = r.info().recentralizacoes
        tocar(atividade, 1300)
        assertEquals("recentralizações", antes + 1, r.info().recentralizacoes)
    }

    @Test
    @PularNoEmulador("eventos injetados não chegam ao app no emulador")
    fun toqueCurtoNaoRecentraliza() = comAtividade { atividade, r ->
        esperar(r) { it.rastreamentoAtivo }
        val antes = r.info().recentralizacoes
        tocar(atividade, 200)
        Thread.sleep(1200)  // passa do tempo do toque longo: não pode disparar depois de soltar
        assertEquals("recentralizações", antes, r.info().recentralizacoes)
    }
}
