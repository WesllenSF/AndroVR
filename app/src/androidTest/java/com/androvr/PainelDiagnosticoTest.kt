package com.androvr

import android.view.View
import android.widget.Switch
import android.widget.TextView
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test
import org.junit.runner.RunWith

/**
 * Tarefa 0.4.8: painel de diagnóstico (qps, tempo de quadro, temperatura, bateria, memória),
 * desligado por padrão e ligado nas configurações, abertas pela engrenagem da tela VR.
 */
@RunWith(AndroidJUnit4::class)
class PainelDiagnosticoTest {
    private val instrumentacao = InstrumentationRegistry.getInstrumentation()
    private val config = Configuracoes(instrumentacao.targetContext)

    @Before
    @After
    fun voltarAoPadrao() {
        config.limpar()
    }

    /** Espera [condicao] (lida na linha principal) por até [limiteMs]. */
    private fun esperar(
        cenario: ActivityScenario<MainActivity>,
        limiteMs: Long = 3000,
        condicao: (MainActivity) -> Boolean,
    ): Boolean {
        val fim = System.currentTimeMillis() + limiteMs
        while (System.currentTimeMillis() < fim) {
            var ok = false
            cenario.onActivity { ok = condicao(it) }
            if (ok) return true
            Thread.sleep(100)
        }
        return false
    }

    private fun texto(a: MainActivity) = a.findViewById<TextView>(R.id.texto_info)

    @Test
    fun padraoEhDesligado() {
        assertFalse(config.painelDiagnostico)
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            Thread.sleep(1200)  // passa de duas atualizações do texto
            cenario.onActivity { a ->
                assertFalse(a.painelLigado)
                assertEquals(View.GONE, texto(a).visibility)
            }
        }
    }

    @Test
    fun painelLigadoMostraAsMedidas() {
        config.painelDiagnostico = true
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            val apareceu = esperar(cenario) { a ->
                texto(a).visibility == View.VISIBLE && texto(a).text.contains("qps |")
            }
            var conteudo = ""
            cenario.onActivity { conteudo = texto(it).text.toString() }
            assertTrue("painel não apareceu: $conteudo", apareceu)
            for (medida in listOf("qps", "quadro médio", "pior", "temperatura", "bateria", "memória: app")) {
                assertTrue("falta \"$medida\" no painel: $conteudo", conteudo.contains(medida))
            }
            // Neste aparelho tudo é informado: nenhuma medida pode ficar sem valor.
            assertFalse("medida sem valor no painel: $conteudo", conteudo.contains("—"))
        }
    }

    @Test
    fun engrenagemAbreAsConfiguracoesELigaOPainel() {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            val monitor = instrumentacao.addMonitor(ConfiguracoesActivity::class.java.name, null, false)
            try {
                cenario.onActivity { it.findViewById<View>(R.id.botao_configuracoes).performClick() }
                val telaConfig = instrumentacao.waitForMonitorWithTimeout(monitor, 5000)
                assertNotNull("as configurações não abriram", telaConfig)
                instrumentacao.runOnMainSync {
                    val chave = telaConfig.findViewById<Switch>(R.id.chave_painel_diagnostico)
                    assertFalse("a chave deveria começar desligada", chave.isChecked)
                    chave.performClick()
                }
                assertTrue("a escolha não foi salva", config.painelDiagnostico)
                instrumentacao.runOnMainSync { telaConfig.finish() }
            } finally {
                instrumentacao.removeMonitor(monitor)
            }
            assertTrue("o painel não ligou ao voltar", esperar(cenario, 5000) { a ->
                a.painelLigado && texto(a).visibility == View.VISIBLE
            })
        }
    }
}
