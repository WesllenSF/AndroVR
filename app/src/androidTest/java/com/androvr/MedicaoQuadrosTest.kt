package com.androvr

import android.os.Build
import android.util.Log
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import com.androvr.core.MedicaoQuadros
import com.androvr.core.ModoEstereo
import com.androvr.core.Renderizador
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Before
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith
import java.util.Locale

/**
 * Tarefas 0.5.1 e 0.5.2: quadros por segundo e atraso entre ler a pose da cabeça e o quadro
 * aparecer na tela, na cena de teste, como no uso de verdade (rastreamento ligado, painel de
 * diagnóstico desligado), com a tela travada em 60 Hz.
 *
 * O resultado vai para o log (etiqueta "AndroVR-Medicao"):
 * `adb logcat -d -s AndroVR-Medicao`
 */
@RunWith(AndroidJUnit4::class)
class MedicaoQuadrosTest {
    @get:Rule
    val emulador = RegraEmulador()

    @Before
    fun painelDesligado() {
        Configuracoes(InstrumentationRegistry.getInstrumentation().targetContext).limpar()
    }

    private fun comAtividade(bloco: (MainActivity, Renderizador) -> Unit) {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            lateinit var a: MainActivity
            cenario.onActivity { a = it }
            bloco(a, a.renderizador)
        }
    }

    private fun esperarQuadros(r: Renderizador) {
        val fim = System.currentTimeMillis() + 5000
        while (r.info().quadros < 10 && System.currentTimeMillis() < fim) Thread.sleep(50)
    }

    @Test
    fun telaTravadaEm60Hz() = comAtividade { a, r ->
        esperarQuadros(r)
        Thread.sleep(500)  // a troca de modo da tela leva alguns quadros
        var hz = 0f
        InstrumentationRegistry.getInstrumentation().runOnMainSync { hz = TelaVr.hzAtual(a) }
        assertEquals("taxa da tela", 60f, hz, 1f)
    }

    private fun medir(a: MainActivity, r: Renderizador, modo: ModoEstereo, segundos: Long): MedicaoQuadros {
        r.definirModoEstereo(modo)
        Thread.sleep(2000)  // aquecimento: troca de modo e primeiros quadros
        var hz = 60f
        InstrumentationRegistry.getInstrumentation().runOnMainSync { hz = TelaVr.hzAtual(a) }
        r.iniciarMedicao(hz.toDouble())
        Thread.sleep(segundos * 1000)
        val m = r.terminarMedicao()
        val i = r.info()
        val atraso = m.atraso?.let {
            String.format(
                Locale.ROOT, "atraso pose→tela: média %.1f ms, mediana %.1f ms, p99 %.1f ms, " +
                    "pior %.1f ms (%d amostras); previsão %.1f ms; até o compositor pegar %.1f ms",
                it.mediaMs, it.medianaMs, it.p99Ms, it.piorMs, it.amostras, i.previsaoMs,
                i.capturaRecenteMs ?: -1.0,
            )
        } ?: "atraso pose→tela: não informado pelo aparelho"
        Log.i(
            "AndroVR-Medicao",
            String.format(
                Locale.ROOT,
                "%s | %s (pedido %s) | tela %.0f Hz | %.1f s, %d quadros | média %.2f qps | " +
                    "mediana %.2f ms | p99 %.2f ms | pior %.2f ms | atrasados %d (%.2f%%) | %s",
                Build.MODEL, i.modoAtivo.name.lowercase(), modo.name.lowercase(), hz, m.segundos,
                m.quadros, m.qpsMedio, m.medianaMs, m.p99Ms, m.piorMs, m.atrasados,
                m.porcentoAtrasados, atraso,
            ),
        )
        return m
    }

    @Test
    @PularNoEmulador("desempenho: a meta de 60 qps vale no celular")
    fun atrasoMedidoAjustaAPrevisao() = comAtividade { _, r ->
        esperarQuadros(r)
        val fim = System.currentTimeMillis() + 5000
        while (r.info().atrasoRecenteMs == null && System.currentTimeMillis() < fim) Thread.sleep(100)
        val i = r.info()
        // Sem a informação do EGL, o app usa a previsão fixa de 50 ms: nada a conferir aqui.
        assumeTrue("o aparelho não informa o momento na tela", i.atrasoMedido)
        val atraso = i.atrasoRecenteMs
        assertTrue("sem amostras de atraso", atraso != null)
        assertTrue("atraso fora do razoável: $atraso ms", atraso!! in 5.0..150.0)
        // A previsão segue o atraso medido (limitada a 10–100 ms).
        assertEquals("previsão", atraso.coerceIn(10.0, 100.0), i.previsaoMs, 5.0)
    }

    @Test
    @PularNoEmulador("desempenho: a meta de 60 qps vale no celular")
    fun sessentaQuadrosEstaveisNaCenaDeTeste() = comAtividade { a, r ->
        esperarQuadros(r)
        try {
            for (modo in listOf(ModoEstereo.AUTOMATICO, ModoEstereo.SEQUENCIAL)) {
                val m = medir(a, r, modo, 15)
                val resumo = "${modo.name.lowercase()}: $m"
                assertTrue("poucos quadros medidos, $resumo", m.quadros > 600)
                assertTrue("média abaixo de 59 qps, $resumo", m.qpsMedio >= 59.0)
                assertTrue("mais de 1% de quadros atrasados, $resumo", m.porcentoAtrasados <= 1.0)
            }
        } finally {
            r.definirModoEstereo(ModoEstereo.AUTOMATICO)
        }
    }
}
