package com.androvr

import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import com.androvr.core.ImagemOlhos
import com.androvr.core.ModoEstereo
import com.androvr.core.Renderizador
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

/**
 * Tarefa 0.4.3: a cena é desenhada uma vez por olho, lado a lado, com o deslocamento entre os
 * olhos (IPD). Não compara pixel a pixel (cada GPU arredonda de um jeito): mede onde os cubos
 * aparecem em cada olho.
 */
@RunWith(AndroidJUnit4::class)
class EstereoTest {
    private data class Centro(val x: Double, val y: Double, val pixels: Int)

    /** Centro dos pixels de uma cor numa metade da imagem (x relativo à metade). */
    private fun centro(img: ImagemOlhos, olho: Int, combina: (IntArray) -> Boolean): Centro? {
        val meia = img.largura / 2
        var sx = 0.0; var sy = 0.0; var n = 0
        for (y in 0 until img.altura step 2) for (x in 0 until meia step 2) {
            if (combina(img.cor(olho * meia + x, y))) { sx += x; sy += y; n++ }
        }
        return if (n == 0) null else Centro(sx / n, sy / n, n)
    }

    private val vermelho = { c: IntArray -> c[0] > 150 && c[1] < 60 && c[2] < 60 }
    private val amarelo = { c: IntArray -> c[0] > 150 && c[1] > 150 && c[2] < 80 }

    private fun capturar(modo: ModoEstereo = ModoEstereo.AUTOMATICO): ImagemOlhos {
        lateinit var renderizador: Renderizador
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            cenario.onActivity { renderizador = it.renderizador }
            esperarTelaDeitada(renderizador)
            // Cabeça parada olhando para a frente: a posição dos cubos não pode depender de como
            // o celular está apoiado.
            renderizador.definirRastreamento(false)
            try {
                renderizador.definirModoEstereo(modo)
                val fim = System.currentTimeMillis() + 5000
                val inicio = renderizador.info().quadros
                while (renderizador.info().quadros < inicio + 5 && System.currentTimeMillis() < fim) Thread.sleep(50)
                val img = renderizador.capturarOlhos(3000)
                assertNotNull("captura não chegou", img)
                return img!!
            } finally {
                renderizador.definirModoEstereo(ModoEstereo.AUTOMATICO)
                renderizador.definirRastreamento(true)
            }
        }
    }

    @Test
    fun imagemTemOsDoisOlhosLadoALado() {
        val img = capturar()
        lateinit var tela: com.androvr.core.TamanhoTela
        ActivityScenario.launch(MainActivity::class.java).use { c -> c.onActivity { tela = TelaVr.tamanhoReal(it) } }
        assertEquals(tela.largura / 2 * 2, img.largura)
        assertEquals(tela.altura, img.altura)
        assertNotNull("cubo vermelho no olho esquerdo", centro(img, 0, vermelho))
        assertNotNull("cubo vermelho no olho direito", centro(img, 1, vermelho))
    }

    @Test
    fun profundidadeCertaNoModoSequencial() = verificarProfundidade(capturar(ModoEstereo.SEQUENCIAL))

    @Test
    fun profundidadeCertaNoModoMultiview() = verificarProfundidade(capturar(ModoEstereo.MULTIVIEW))

    @Test
    fun objetoPertoTemMaisDeslocamentoEntreOsOlhosQueObjetoLonge() = verificarProfundidade(capturar())

    private fun verificarProfundidade(img: ImagemOlhos) {
        val vermelhoEsq = centro(img, 0, vermelho)!!
        val vermelhoDir = centro(img, 1, vermelho)!!
        val amareloEsq = centro(img, 0, amarelo)!!
        val amareloDir = centro(img, 1, amarelo)!!
        val dispVermelho = vermelhoEsq.x - vermelhoDir.x   // a 1 m
        val dispAmarelo = amareloEsq.x - amareloDir.x      // a 8 m
        // No olho esquerdo o objeto aparece mais à direita (disparidade positiva).
        assertTrue("disparidade do vermelho: $dispVermelho", dispVermelho > 10)
        assertTrue("disparidade do amarelo: $dispAmarelo", dispAmarelo > 0)
        assertTrue("perto ($dispVermelho) deveria deslocar mais que longe ($dispAmarelo)", dispVermelho > dispAmarelo * 4)
        // Mesma altura nos dois olhos (sem desalinhamento vertical).
        assertEquals(vermelhoEsq.y, vermelhoDir.y, 2.0)
    }
}
