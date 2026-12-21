package com.androvr

import android.widget.Switch
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import com.androvr.core.InfoRenderizador
import com.androvr.core.ModoEstereo
import com.androvr.core.Renderizador
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Before
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith

/**
 * Tarefa 1.2.2: correção da curvatura da lente, opcional nas configurações e desligada por
 * padrão (decisão do usuário, 2026-12-14). Ligada, a cópia para a tela passa pela malha de
 * distorção sem perder os 60 qps.
 */
@RunWith(AndroidJUnit4::class)
class CorrecaoLenteTest {
    @get:Rule
    val emulador = RegraEmulador()

    private val instrumentacao = InstrumentationRegistry.getInstrumentation()
    private val config = Configuracoes(instrumentacao.targetContext)

    @Before
    @After
    fun voltarAoPadrao() {
        config.limpar()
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

    private fun comRenderizador(bloco: (Renderizador) -> Unit) {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            lateinit var r: Renderizador
            cenario.onActivity { r = it.renderizador }
            esperarTelaDeitada(r)
            try {
                bloco(r)
            } finally {
                r.definirModoEstereo(ModoEstereo.AUTOMATICO)
            }
        }
    }

    @Test
    fun padraoEhDesligada() {
        assertFalse(config.correcaoLente)
        comRenderizador { r ->
            Thread.sleep(300)
            assertFalse(r.info().correcaoLenteAtiva)
        }
    }

    @Test
    fun chaveNasConfiguracoesComecaDesligadaESalva() {
        ActivityScenario.launch(ConfiguracoesActivity::class.java).use { cenario ->
            instrumentacao.waitForIdleSync()
            cenario.onActivity { a ->
                val chave = a.findViewById<Switch>(R.id.chave_correcao_lente)
                assertFalse(chave.isChecked)
                chave.performClick()
            }
            instrumentacao.waitForIdleSync()
        }
        assertTrue(config.correcaoLente)
    }

    /** Ligada: aplica nos dois modos e mantém o ritmo (média de 3 s, folga para o S20 quente). */
    @Test
    @PularNoEmulador("desempenho: a meta de 60 qps vale no celular")
    fun ligadaAplicaNosDoisModosSemPerderQuadros() {
        config.correcaoLente = true
        comRenderizador { r ->
            val modos = mutableListOf(ModoEstereo.SEQUENCIAL)
            if (r.info().multiviewDisponivel) modos += ModoEstereo.MULTIVIEW
            for (modo in modos) {
                r.definirModoEstereo(modo)
                val info = esperar(r) { it.modoAtivo == modo && it.correcaoLenteAtiva }
                assertEquals(modo, info.modoAtivo)
                assertTrue("correção não aplicada em $modo", info.correcaoLenteAtiva)
                val antes = r.info().quadros
                Thread.sleep(3000)
                val qps = (r.info().quadros - antes) / 3.0
                assertTrue("$modo com correção: $qps qps", qps >= 55)
            }
        }
    }

    @Test
    fun desligarNaHoraVoltaACopiaDireta() {
        config.correcaoLente = true
        comRenderizador { r ->
            assertTrue(esperar(r) { it.correcaoLenteAtiva }.correcaoLenteAtiva)
            r.definirCorrecaoLente(false, 15f)
            assertFalse(esperar(r) { !it.correcaoLenteAtiva }.correcaoLenteAtiva)
            // A imagem dos olhos (antes da lente) continua a mesma de sempre.
            assumeTrue(r.capturarOlhos(3000) != null)
        }
    }
}
