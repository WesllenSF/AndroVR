package com.androvr

import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import com.androvr.core.ImagemOlhos
import com.androvr.core.InfoRenderizador
import com.androvr.core.ModoEstereo
import com.androvr.core.Nucleo
import com.androvr.core.Renderizador
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Test
import org.junit.runner.RunWith

/** Tarefa 0.4.4: multiview quando o aparelho suportar, com detecção e alternativa. */
@RunWith(AndroidJUnit4::class)
class MultiviewTest {
    private fun comRenderizador(bloco: (Renderizador) -> Unit) {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            lateinit var r: Renderizador
            cenario.onActivity { r = it.renderizador }
            esperarTelaDeitada(r)
            // Cabeça parada: as imagens comparadas não podem depender de como o celular está.
            r.definirRastreamento(false)
            try {
                bloco(r)
            } finally {
                r.definirModoEstereo(ModoEstereo.AUTOMATICO)
                r.definirRastreamento(true)
            }
        }
    }

    /** Pede o modo e espera até estar em uso (alguns quadros depois). */
    private fun usarModo(r: Renderizador, modo: ModoEstereo, esperado: ModoEstereo): InfoRenderizador {
        r.definirModoEstereo(modo)
        val fim = System.currentTimeMillis() + 5000
        var info = r.info()
        val inicio = info.quadros
        while ((info.modoAtivo != esperado || info.quadros < inicio + 3) && System.currentTimeMillis() < fim) {
            Thread.sleep(50)
            info = r.info()
        }
        assertEquals("modo em uso", esperado, info.modoAtivo)
        return info
    }

    private fun capturar(r: Renderizador): ImagemOlhos {
        val img = r.capturarOlhos(3000)
        assertNotNull("captura não chegou", img)
        return img!!
    }

    @Test
    fun automaticoUsaMultiviewQuandoDisponivel() = comRenderizador { r ->
        val info = usarModo(r, ModoEstereo.AUTOMATICO,
            if (r.info().multiviewDisponivel) ModoEstereo.MULTIVIEW else ModoEstereo.SEQUENCIAL)
        assertTrue(info.modoAtivo != ModoEstereo.AUTOMATICO)
    }

    @Test
    fun sequencialForcadoFunciona() = comRenderizador { r ->
        usarModo(r, ModoEstereo.SEQUENCIAL, ModoEstereo.SEQUENCIAL)
    }

    @Test
    fun multiviewSemSuporteCaiNoSequencial() = comRenderizador { r ->
        val disponivel = r.info().multiviewDisponivel
        usarModo(r, ModoEstereo.MULTIVIEW, if (disponivel) ModoEstereo.MULTIVIEW else ModoEstereo.SEQUENCIAL)
    }

    @Test
    fun multiviewDesenhaAMesmaImagemQueOSequencial() = comRenderizador { r ->
        assumeTrue("aparelho sem multiview", r.info().multiviewDisponivel)
        usarModo(r, ModoEstereo.SEQUENCIAL, ModoEstereo.SEQUENCIAL)
        val sequencial = capturar(r)
        usarModo(r, ModoEstereo.MULTIVIEW, ModoEstereo.MULTIVIEW)
        val multiview = capturar(r)
        assertEquals(sequencial.largura, multiview.largura)
        assertEquals(sequencial.altura, multiview.altura)
        val (diferentes, maior) = Nucleo.compararImagens(
            sequencial.rgba, multiview.rgba, sequencial.largura, sequencial.altura, 8,
        )!!
        val total = sequencial.largura * sequencial.altura
        // Mesma cena, mesmas matrizes: só bordas de linhas podem variar um pouco entre os modos.
        assertTrue("$diferentes de $total pixels diferentes (maior diferença $maior)", diferentes < total / 1000)
    }
}
