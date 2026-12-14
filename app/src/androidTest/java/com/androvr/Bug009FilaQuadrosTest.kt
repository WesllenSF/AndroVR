package com.androvr

import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import com.androvr.core.ModoEstereo
import com.androvr.core.Renderizador
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Before
import org.junit.Test
import org.junit.runner.RunWith

/**
 * BUG-009: o laço desenhava quadros adiantados até encher a fila da superfície, e cada quadro
 * esperava 3 a 4 períodos da tela depois de a pose ser lida (~75 ms no S20 a 60 Hz).
 * Com o desenho no ritmo da tela, o atraso pose → tela tem que ficar perto de 2 períodos.
 */
@RunWith(AndroidJUnit4::class)
class Bug009FilaQuadrosTest {
    @Before
    fun painelDesligado() {
        Configuracoes(InstrumentationRegistry.getInstrumentation().targetContext).limpar()
    }

    private fun conferir(r: Renderizador, momento: String) {
        Thread.sleep(4000)  // a fila esvazia em ~1 s e a mediana recente cobre os últimos 2 s
        val i = r.info()
        val atraso = i.atrasoRecenteMs!!
        // 2,7 períodos de 60 Hz: folga para a composição da tela, longe dos 3+ da fila cheia.
        assertTrue("$momento: atraso pose → tela de %.1f ms (máximo 45 ms)".format(atraso), atraso <= 45.0)
        assertTrue("$momento: caiu de 60 qps: %.1f".format(i.qps), i.qps >= 58.0)
    }

    @Test
    fun atrasoPoseTelaAoAbrirVariasVezes() {
        // Cada abertura cria uma superfície nova (fila nova): em nenhuma pode sobrar quadro.
        repeat(4) { vez ->
            ActivityScenario.launch(MainActivity::class.java).use { cenario ->
                lateinit var r: Renderizador
                cenario.onActivity { r = it.renderizador }
                val fim = System.currentTimeMillis() + 5000
                while (r.info().atrasoRecenteMs == null && System.currentTimeMillis() < fim) Thread.sleep(100)
                assumeTrue("o aparelho não informa o momento na tela", r.info().atrasoMedido)
                conferir(r, "abertura ${vez + 1}")
            }
        }
    }

    @Test
    fun atrasoPoseTelaSemFilaDeQuadros() {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            lateinit var r: Renderizador
            cenario.onActivity { r = it.renderizador }
            val fim = System.currentTimeMillis() + 5000
            while (r.info().atrasoRecenteMs == null && System.currentTimeMillis() < fim) Thread.sleep(100)
            assumeTrue("o aparelho não informa o momento na tela", r.info().atrasoMedido)
            conferir(r, "ao abrir")
            // Trocar o modo de estéreo recria os recursos de desenho e pode deixar um quadro a
            // mais na fila: ele tem que sair sozinho.
            try {
                for (modo in listOf(ModoEstereo.SEQUENCIAL, ModoEstereo.AUTOMATICO, ModoEstereo.SEQUENCIAL)) {
                    r.definirModoEstereo(modo)
                    conferir(r, "depois de trocar para ${modo.name.lowercase()}")
                }
            } finally {
                r.definirModoEstereo(ModoEstereo.AUTOMATICO)
            }
        }
    }
}
