package com.androvr

import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import com.androvr.core.ImagemOlhos
import com.androvr.core.Renderizador
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test
import org.junit.runner.RunWith
import kotlin.math.abs

/**
 * Tarefa 1.2.3: IPD, deslocamento por olho e máscara das bordas do perfil, valendo com a
 * correção da curvatura ligada ou desligada (decisão do usuário, 2026-12-14). Rastreamento
 * desligado: as imagens não dependem de como o celular está.
 */
@RunWith(AndroidJUnit4::class)
class PerfilNaTelaTest {
    private val instrumentacao = InstrumentationRegistry.getInstrumentation()
    private val config = Configuracoes(instrumentacao.targetContext)

    @Before
    @After
    fun voltarAoPadrao() {
        config.limpar()
    }

    private class Contexto(val r: Renderizador, val pixelsPorMm: Float)

    private fun comTela(bloco: (Contexto) -> Unit) {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            lateinit var c: Contexto
            cenario.onActivity { c = Contexto(it.renderizador, TelaVr.pixelsPorMm(it)) }
            esperarTelaDeitada(c.r)
            c.r.definirRastreamento(false)
            try {
                bloco(c)
            } finally {
                c.r.definirPerfil(PADRAO)
                c.r.definirCorrecaoLente(false, c.pixelsPorMm)
                c.r.definirRastreamento(true)
            }
        }
    }

    /** Aplica o perfil e espera alguns quadros com ele. */
    private fun usar(c: Contexto, perfil: String, curvatura: Boolean = false) {
        assertTrue("perfil recusado", c.r.definirPerfil(perfil))
        c.r.definirCorrecaoLente(curvatura, c.pixelsPorMm)
        val inicio = c.r.info().quadros
        while (c.r.info().quadros < inicio + 4) Thread.sleep(20)
    }

    private fun tela(c: Contexto) = assertNotNullE(c.r.capturarTela(3000), "captura da tela")
    private fun olhos(c: Contexto) = assertNotNullE(c.r.capturarOlhos(3000), "captura dos olhos")

    private fun <T> assertNotNullE(v: T?, msg: String): T {
        assertNotNull(msg, v)
        return v!!
    }

    private fun vermelho(p: IntArray) = p[0] > 150 && p[1] < 60 && p[2] < 60

    /** Centro x dos pixels vermelhos (cubo da frente) na faixa [x0, x1) da imagem. */
    private fun centroVermelhoX(img: ImagemOlhos, x0: Int, x1: Int): Double {
        var soma = 0.0
        var n = 0
        for (y in 0 until img.altura step 2) for (x in x0 until x1 step 2) {
            if (vermelho(img.cor(x, y))) { soma += x; n++ }
        }
        assertTrue("cubo vermelho não encontrado", n > 20)
        return soma / n
    }

    private fun disparidade(img: ImagemOlhos): Double {
        val meio = img.largura / 2
        return centroVermelhoX(img, 0, meio) - (centroVermelhoX(img, meio, img.largura) - meio)
    }

    @Test
    fun ipdMaiorAfastaAsImagensDosOlhos() = comTela { c ->
        usar(c, "androvr-perfil 1\nipd_mm=55\n")
        val pequena = disparidade(olhos(c))
        usar(c, "androvr-perfil 1\nipd_mm=75\n")
        val grande = disparidade(olhos(c))
        assertTrue("disparidade com IPD 55: $pequena; com 75: $grande", grande > pequena + 5)
    }

    @Test
    fun deslocamentoMoveSoOOlhoEscolhido() = comTela { c ->
        for (curvatura in listOf(false, true)) {
            usar(c, PADRAO, curvatura)
            val antes = tela(c)
            usar(c, "androvr-perfil 1\nolho_esquerdo_horizontal_mm=4\n", curvatura)
            val depois = tela(c)
            val meio = antes.largura / 2
            val esperado = 4 * c.pixelsPorMm
            val movEsq = centroVermelhoX(depois, 0, meio) - centroVermelhoX(antes, 0, meio)
            val movDir = centroVermelhoX(depois, meio, antes.largura) - centroVermelhoX(antes, meio, antes.largura)
            assertEquals("olho esquerdo (curvatura $curvatura)", esperado.toDouble(), movEsq, esperado * 0.15)
            assertTrue("olho direito mexeu $movDir px (curvatura $curvatura)", abs(movDir) < 2)
        }
    }

    @Test
    fun mascaraApagaOsCantos() = comTela { c ->
        usar(c, PADRAO)
        val sem = tela(c)
        val canto = intArrayOf(sem.largura / 4, 5)  // alto da imagem do olho esquerdo, no meio
        assertTrue("sem máscara o canto já está preto", sem.cor(canto[0], canto[1]).sum() > 30)
        usar(c, "androvr-perfil 1\nmascara_ligada=1\nmascara_raio=0.7\nmascara_suavidade=0\n")
        val com = tela(c)
        assertTrue("a máscara não apagou o alto do olho", com.cor(canto[0], canto[1]).sum() < 10)
        val meio = com.cor(com.largura / 4, com.altura / 2)
        assertTrue("a máscara apagou o centro do olho", meio.sum() > 30)
    }

    @Test
    fun perfilPadraoNaoMudaATela() = comTela { c ->
        usar(c, PADRAO)
        val telaPadrao = tela(c)
        val olhosPadrao = olhos(c)
        // Sem curvatura, deslocamento nem máscara: a tela é a cópia direta da imagem dos olhos.
        assertEquals(olhosPadrao.largura, telaPadrao.largura)
        assertEquals(olhosPadrao.altura, telaPadrao.altura)
        var diferentes = 0
        for (y in 0 until telaPadrao.altura step 7) for (x in 0 until telaPadrao.largura step 7) {
            val a = telaPadrao.cor(x, y)
            val b = olhosPadrao.cor(x, y)
            if ((0..2).any { abs(a[it] - b[it]) > 8 }) diferentes++
        }
        assertTrue("$diferentes pixels diferentes", diferentes < 20)
    }

    private companion object {
        const val PADRAO = "androvr-perfil 1\n"
    }
}
