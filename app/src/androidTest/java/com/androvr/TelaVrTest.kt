package com.androvr

import android.content.pm.ActivityInfo
import android.content.res.Configuration
import android.view.ViewGroup
import android.view.WindowManager
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

/** Tarefa 0.4.1: tela cheia, paisagem, tela ligada e tamanho real da tela. */
@RunWith(AndroidJUnit4::class)
class TelaVrTest {
    private fun comAtividade(bloco: (MainActivity) -> Unit) {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            // Se o celular estava na vertical, o giro para paisagem e o sumiço das barras levam
            // um tempo variável: espera até o conteúdo estar em paisagem (no máximo 5 s).
            val limite = System.currentTimeMillis() + 5000
            var pronto = false
            while (!pronto && System.currentTimeMillis() < limite) {
                InstrumentationRegistry.getInstrumentation().waitForIdleSync()
                cenario.onActivity { a ->
                    val conteudo = a.findViewById<ViewGroup>(android.R.id.content)
                    pronto = a.resources.configuration.orientation == Configuration.ORIENTATION_LANDSCAPE &&
                        conteudo.width == TelaVr.tamanhoReal(a).largura
                }
                if (!pronto) Thread.sleep(100)
            }
            cenario.onActivity(bloco)
        }
    }

    @Test
    fun telaFicaLigada() = comAtividade { a ->
        val flags = a.window.attributes.flags
        assertTrue(flags and WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON != 0)
    }

    @Test
    fun orientacaoEhPaisagemFixa() = comAtividade { a ->
        assertEquals(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE, a.requestedOrientation)
        assertEquals(Configuration.ORIENTATION_LANDSCAPE, a.resources.configuration.orientation)
    }

    @Test
    fun tamanhoRealEhMaiorOuIgualAoDaJanelaComBarras() = comAtividade { a ->
        val real = TelaVr.tamanhoReal(a)
        val metricas = a.resources.displayMetrics
        assertTrue("largura real ${real.largura} < ${metricas.widthPixels}", real.largura >= metricas.widthPixels)
        assertTrue(real.largura >= real.altura)
    }

    @Test
    fun conteudoOcupaATelaInteira() = comAtividade { a ->
        val real = TelaVr.tamanhoReal(a)
        val conteudo = a.findViewById<ViewGroup>(android.R.id.content)
        assertEquals("largura do conteúdo", real.largura, conteudo.width)
        assertEquals("altura do conteúdo", real.altura, conteudo.height)
    }
}
