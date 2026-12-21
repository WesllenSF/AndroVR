package com.androvr

import androidx.lifecycle.Lifecycle
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import com.androvr.core.InfoRenderizador
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith

/** Tarefa 0.4.2: contexto OpenGL ES 3.0 em C++ com laço de renderização próprio. */
@RunWith(AndroidJUnit4::class)
class RenderizadorTest {
    @get:Rule
    val emulador = RegraEmulador()

    /** Espera até [condicao] valer (no máximo [limiteMs]) e devolve a última informação lida. */
    private fun esperar(
        cenario: ActivityScenario<MainActivity>,
        limiteMs: Long = 5000,
        condicao: (InfoRenderizador) -> Boolean,
    ): InfoRenderizador {
        val fim = System.currentTimeMillis() + limiteMs
        lateinit var info: InfoRenderizador
        do {
            cenario.onActivity { info = it.renderizador.info() }
            if (condicao(info)) return info
            Thread.sleep(100)
        } while (System.currentTimeMillis() < fim)
        return info
    }

    @Test
    fun contextoEhOpenGlEs3OuMaisNovo() {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            val info = esperar(cenario) { it.quadros > 0 }
            assertTrue("nenhum quadro desenhado", info.quadros > 0)
            assertTrue("versão: ${info.versaoGl}", info.glMaior > 3 || (info.glMaior == 3 && info.glMenor >= 0))
        }
    }

    @Test
    @PularNoEmulador("desempenho: a meta de 60 qps vale no celular")
    fun desenhaPertoDe60QuadrosPorSegundo() {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            // 2 s de aquecimento: a primeira janela de medida inclui a criação da superfície.
            esperar(cenario) { it.quadros > 0 }
            Thread.sleep(2000)
            val info = esperar(cenario, 3000) { it.qps >= 55 }
            assertTrue("qps = ${info.qps}", info.qps >= 55)
        }
    }

    @Test
    fun superficieOcupaATelaInteira() {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            lateinit var real: com.androvr.core.TamanhoTela
            cenario.onActivity { real = TelaVr.tamanhoReal(it) }
            val info = esperar(cenario) { it.largura == real.largura && it.altura == real.altura }
            assertTrue("superfície ${info.largura}x${info.altura}, tela ${real.largura}x${real.altura}",
                info.largura == real.largura && info.altura == real.altura)
        }
    }

    @Test
    fun continuaDesenhandoDepoisDePausarERetomar() {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            esperar(cenario) { it.quadros > 30 }
            cenario.moveToState(Lifecycle.State.CREATED) // pausa (a superfície some)
            lateinit var pausado: InfoRenderizador
            cenario.onActivity { pausado = it.renderizador.info() }
            Thread.sleep(500)
            lateinit var aindaPausado: InfoRenderizador
            cenario.onActivity { aindaPausado = it.renderizador.info() }
            assertTrue("desenhou pausado: ${pausado.quadros} -> ${aindaPausado.quadros}",
                aindaPausado.quadros - pausado.quadros <= 2)

            cenario.moveToState(Lifecycle.State.RESUMED)
            val depois = esperar(cenario) { it.quadros > aindaPausado.quadros + 30 }
            assertTrue("não voltou a desenhar: ${aindaPausado.quadros} -> ${depois.quadros}",
                depois.quadros > aindaPausado.quadros + 30)
        }
    }
}
