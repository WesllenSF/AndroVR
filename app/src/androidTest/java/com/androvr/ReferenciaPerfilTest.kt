package com.androvr

import android.graphics.Bitmap
import android.util.Log
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import com.androvr.core.Nucleo
import com.androvr.core.Renderizador
import org.junit.After
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test
import org.junit.runner.RunWith
import java.io.File
import java.nio.ByteBuffer

/**
 * Tarefa 1.2.4: imagem de referência com perfil conhecido. O padrão de alinhamento (grade, círculo,
 * cruz e tracinhos na cor de cada olho) vira a imagem dos dois olhos; a tela que a GPU desenha (curvatura, deslocamento, máscara) é comparada com o
 * compositor por software do núcleo (o mesmo que gera as referências aprovadas no PC), com a tela
 * e a densidade deste aparelho. Tolerância pequena: cada GPU arredonda de um jeito.
 *
 * Números em `adb logcat -s AndroVR-Referencia`. Na falha, as imagens ficam em
 * /sdcard/Android/data/com.androvr.test/files/referencias-falhas/.
 */
@RunWith(AndroidJUnit4::class)
class ReferenciaPerfilTest {
    private val instrumentacao = InstrumentationRegistry.getInstrumentation()
    private val config = Configuracoes(instrumentacao.targetContext)

    @Before
    @After
    fun voltarAoPadrao() {
        config.limpar()
    }

    private class Contexto(val r: Renderizador, val pixelsPorMm: Float)

    private fun comGrade(bloco: (Contexto) -> Unit) {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            lateinit var c: Contexto
            cenario.onActivity { c = Contexto(it.renderizador, TelaVr.pixelsPorMm(it)) }
            esperarTelaDeitada(c.r)
            c.r.definirRastreamento(false)
            c.r.definirGrade(true)
            try {
                bloco(c)
            } finally {
                c.r.definirGrade(false)
                c.r.definirPerfil(PADRAO)
                c.r.definirCorrecaoLente(false, c.pixelsPorMm)
                c.r.definirRastreamento(true)
            }
        }
    }

    private fun usar(c: Contexto, perfil: String, curvatura: Boolean) {
        assertTrue("perfil recusado", c.r.definirPerfil(perfil))
        c.r.definirCorrecaoLente(curvatura, c.pixelsPorMm)
        val inicio = c.r.info().quadros
        while (c.r.info().quadros < inicio + 4) Thread.sleep(20)
    }

    /** Compara a tela da GPU com o compositor por software e grava as duas se não baterem. */
    private fun conferir(c: Contexto, nome: String, perfil: String, curvatura: Boolean) {
        usar(c, perfil, curvatura)
        val olhos = assertNotNull(c.r.capturarOlhos(3000), "captura dos olhos")
        val tela = assertNotNull(c.r.capturarTela(3000), "captura da tela")
        val esperada = assertNotNull(
            Nucleo.comporTela(
                olhos.rgba, olhos.largura, olhos.altura, perfil, tela.largura, tela.altura,
                c.pixelsPorMm, curvatura,
            ),
            "compositor por software",
        )
        val (diferentes, maior) = assertNotNull(
            Nucleo.compararImagens(esperada, tela.rgba, tela.largura, tela.altura, TOLERANCIA_CANAL),
            "comparação",
        ).let { it[0] to it[1] }
        val total = tela.largura * tela.altura
        val limite = (total * FRACAO_PIXELS_PERMITIDA).toInt()
        Log.i(
            TAG,
            "$nome: ${tela.largura}x${tela.altura}, $diferentes pixels acima de $TOLERANCIA_CANAL " +
                "(limite $limite), maior diferença $maior",
        )
        if (diferentes > limite) {
            gravar("$nome.gpu", tela.rgba, tela.largura, tela.altura)
            gravar("$nome.software", esperada, tela.largura, tela.altura)
        }
        assertTrue(
            "$nome: $diferentes pixels diferentes da referência por software (limite $limite, maior " +
                "diferença $maior)",
            diferentes <= limite,
        )
    }

    @Test
    fun imagemDosOlhosEhOPadraoDeCadaOlho() = comGrade { c ->
        usar(c, PADRAO, curvatura = false)
        val olhos = assertNotNull(c.r.capturarOlhos(3000), "captura dos olhos")
        val larguraOlho = olhos.largura / 2
        for (olho in 0..1) {
            val grade = Nucleo.gerarPadraoAlinhamento(larguraOlho, olhos.altura, olho)
            for (y in 0 until olhos.altura) {
                val inicio = (y * olhos.largura + olho * larguraOlho) * 4
                val linha = olhos.rgba.copyOfRange(inicio, inicio + larguraOlho * 4)
                val esperada = grade.copyOfRange(y * larguraOlho * 4, (y + 1) * larguraOlho * 4)
                assertArrayEquals("olho $olho, linha $y", esperada, linha)
            }
        }
    }

    @Test
    fun padraoComPerfilPadraoECurvatura() = comGrade { c ->
        conferir(c, "tela_alinhamento_perfil_padrao", PADRAO, curvatura = true)
    }

    @Test
    fun padraoComPerfilAjustadoECurvatura() = comGrade { c ->
        conferir(c, "tela_alinhamento_perfil_ajustado", AJUSTADO, curvatura = true)
    }

    @Test
    fun padraoComPerfilAjustadoSemCurvatura() = comGrade { c ->
        conferir(c, "tela_alinhamento_perfil_ajustado_sem_curvatura", AJUSTADO, curvatura = false)
    }

    @Test
    fun padraoSaiQuandoDesligado() = comGrade { c ->
        usar(c, PADRAO, curvatura = false)
        val comGrade = assertNotNull(c.r.capturarOlhos(3000), "captura com a grade")
        c.r.definirGrade(false)
        val inicio = c.r.info().quadros
        while (c.r.info().quadros < inicio + 4) Thread.sleep(20)
        val semGrade = assertNotNull(c.r.capturarOlhos(3000), "captura sem a grade")
        assertEquals(comGrade.largura, semGrade.largura)
        assertTrue("a cena não voltou no lugar da grade", !comGrade.rgba.contentEquals(semGrade.rgba))
    }

    private fun gravar(nome: String, rgba: ByteArray, largura: Int, altura: Int) {
        val pasta = File(instrumentacao.context.getExternalFilesDir(null), "referencias-falhas").apply { mkdirs() }
        val bitmap = Bitmap.createBitmap(largura, altura, Bitmap.Config.ARGB_8888)
        bitmap.copyPixelsFromBuffer(ByteBuffer.wrap(rgba))
        File(pasta, "$nome.png").outputStream().use { bitmap.compress(Bitmap.CompressFormat.PNG, 100, it) }
    }

    private fun <T> assertNotNull(v: T?, msg: String): T {
        assertNotNull(msg, v)
        return v!!
    }

    private companion object {
        const val TAG = "AndroVR-Referencia"
        const val PADRAO = "androvr-perfil 1\n"

        /** O mesmo perfil de core/src/test/cpp/compositor_software_test.cpp (referência no PC). */
        const val AJUSTADO = "androvr-perfil 1\n" +
            "olho_esquerdo_horizontal_mm=1.5\nolho_esquerdo_vertical_mm=-1\n" +
            "olho_direito_horizontal_mm=-2\nolho_direito_vertical_mm=0.5\n" +
            "distancia_lentes_mm=63\nk1=0.3\nk2=0.1\n" +
            "mascara_ligada=1\nmascara_raio=0.9\nmascara_suavidade=0.05\n"

        /** Diferença aceita por canal (0–255) e fração de pixels que pode passar dela. */
        const val TOLERANCIA_CANAL = 24
        const val FRACAO_PIXELS_PERMITIDA = 0.001
    }
}
