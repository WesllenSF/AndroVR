package com.androvr

import android.app.AlertDialog
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import com.androvr.core.MemoriaAparelho
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

/** Tarefa 0.4.7: RAM total do aparelho e aviso da regra de memória antes de ligar um recurso. */
@RunWith(AndroidJUnit4::class)
class RegraMemoriaTest {
    private val gib = 1024L * 1024 * 1024
    private val tresGb = MemoriaAparelho((2.7 * gib).toLong())
    private val seisGb = MemoriaAparelho((5.4 * gib).toLong())

    @Test
    fun leARamDoAparelho() {
        val contexto = InstrumentationRegistry.getInstrumentation().targetContext
        val m = MemoriaAparelho.doAparelho(contexto)
        // Os aparelhos de teste têm de 4 GB (Redmi) a 6 GB (S20); nenhum celular atual passa de 24.
        assertTrue("RAM lida: ${m.gbNominais} GB", m.gbNominais in MemoriaAparelho.BASE_GB..24)
    }

    private fun comAtividade(bloco: (MainActivity) -> Unit) {
        ActivityScenario.launch(MainActivity::class.java).use { it.onActivity(bloco) }
    }

    /**
     * Abre o aviso para um aparelho de 3 GB, toca no [botao] e devolve se o recurso ligou e se o
     * aviso continuou aberto. O botão do aviso responde depois do toque (mensagem na fila da
     * linha principal), por isso espera a fila esvaziar antes de conferir.
     */
    private fun tocarNoAviso(botao: Int): Pair<Boolean, Boolean> {
        var ligou = false
        lateinit var aviso: AlertDialog
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            cenario.onActivity { a ->
                aviso = AvisoMemoria.ligarRecurso(a, "Teste", 4, tresGb) { ligou = true }!!
                assertTrue(aviso.isShowing)
                assertFalse("ligou antes da escolha", ligou)
                aviso.getButton(botao).performClick()
            }
            InstrumentationRegistry.getInstrumentation().waitForIdleSync()
            var aberto = true
            cenario.onActivity { aberto = aviso.isShowing }
            return ligou to aberto
        }
    }

    @Test
    fun comRamSuficienteLigaDireto() = comAtividade { a ->
        var ligou = false
        val aviso = AvisoMemoria.ligarRecurso(a, "Teste", 4, seisGb) { ligou = true }
        assertNull(aviso)
        assertTrue(ligou)
    }

    @Test
    fun comPoucaRamAvisaESoLigaSeOUsuarioEscolher() {
        val (ligou, aberto) = tocarNoAviso(AlertDialog.BUTTON_POSITIVE)
        assertTrue("não ligou", ligou)
        assertFalse("aviso continuou aberto", aberto)
    }

    @Test
    fun cancelarNaoLiga() {
        val (ligou, aberto) = tocarNoAviso(AlertDialog.BUTTON_NEGATIVE)
        assertFalse("ligou mesmo cancelando", ligou)
        assertFalse("aviso continuou aberto", aberto)
    }
}
