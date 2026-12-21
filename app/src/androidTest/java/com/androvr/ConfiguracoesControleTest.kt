package com.androvr

import android.os.SystemClock
import android.view.InputDevice
import android.view.KeyEvent
import android.widget.Button
import android.widget.RadioButton
import android.widget.TextView
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith

/**
 * Tarefa 1.1.3: seção "Controle" das configurações: nomes PlayStation/Xbox, trocar o botão de
 * uma ação apertando o botão novo e teste ao vivo do joystick.
 */
@RunWith(AndroidJUnit4::class)
class ConfiguracoesControleTest {
    @get:Rule
    val emulador = RegraEmulador()

    private val instrumentacao = InstrumentationRegistry.getInstrumentation()
    private val config = Configuracoes(instrumentacao.targetContext)

    @Before
    @After
    fun voltarAoPadrao() {
        config.limpar()
    }

    private fun tecla(codigo: Int, apertou: Boolean) {
        val agora = SystemClock.uptimeMillis()
        val evento = KeyEvent(
            agora, agora, if (apertou) KeyEvent.ACTION_DOWN else KeyEvent.ACTION_UP, codigo, 0, 0,
            0, 0, 0, InputDevice.SOURCE_GAMEPAD,
        )
        assertTrue("evento não injetado", instrumentacao.uiAutomation.injectInputEvent(evento, true))
        instrumentacao.waitForIdleSync()
    }

    private fun comTela(bloco: (ActivityScenario<ConfiguracoesActivity>) -> Unit) {
        ActivityScenario.launch(ConfiguracoesActivity::class.java).use { cenario ->
            instrumentacao.waitForIdleSync()
            bloco(cenario)
        }
    }

    private fun botaoDaAcao(a: ConfiguracoesActivity, acao: AcaoControle) =
        a.window.decorView.findViewWithTag<Button>("mapear_${acao.name}")

    @Test
    fun padraoPlayStationComOsBotoesEscolhidos() = comTela { cenario ->
        cenario.onActivity { a ->
            assertTrue(a.findViewById<RadioButton>(R.id.estilo_playstation).isChecked)
            assertEquals("Selecionar: ✕", botaoDaAcao(a, AcaoControle.SELECIONAR).text)
            assertEquals("Voltar: ◯", botaoDaAcao(a, AcaoControle.VOLTAR).text)
            assertEquals("Menu: Options", botaoDaAcao(a, AcaoControle.MENU).text)
            assertEquals("Recentralizar (segurar 1 s): Options", botaoDaAcao(a, AcaoControle.RECENTRALIZAR).text)
        }
    }

    @Test
    fun trocarParaXboxMudaOsNomes() = comTela { cenario ->
        cenario.onActivity { a -> a.findViewById<RadioButton>(R.id.estilo_xbox).performClick() }
        instrumentacao.waitForIdleSync()
        cenario.onActivity { a ->
            assertEquals("Selecionar: A", botaoDaAcao(a, AcaoControle.SELECIONAR).text)
            assertEquals("Menu: Menu", botaoDaAcao(a, AcaoControle.MENU).text)
        }
        assertEquals(EstiloControle.XBOX, config.estiloControle)
    }

    @Test
    @PularNoEmulador("eventos injetados não chegam ao app no emulador")
    fun tocarNaAcaoEApertarOBotaoNovoSalva() = comTela { cenario ->
        cenario.onActivity { a -> botaoDaAcao(a, AcaoControle.VOLTAR).performClick() }
        instrumentacao.waitForIdleSync()
        cenario.onActivity { a -> assertEquals(AcaoControle.VOLTAR, a.aguardandoBotao) }
        tecla(KeyEvent.KEYCODE_BUTTON_Y, true)  // △
        tecla(KeyEvent.KEYCODE_BUTTON_Y, false)
        cenario.onActivity { a ->
            assertNull(a.aguardandoBotao)
            assertEquals("Voltar: △", botaoDaAcao(a, AcaoControle.VOLTAR).text)
        }
        assertEquals(BotaoControle.Y, config.mapeamentoControle.botao(AcaoControle.VOLTAR))

        // Restaurar volta ao padrão.
        cenario.onActivity { a -> a.findViewById<Button>(R.id.botao_restaurar_controle).performClick() }
        instrumentacao.waitForIdleSync()
        assertEquals(MapeamentoControle(), config.mapeamentoControle)
    }

    @Test
    @PularNoEmulador("eventos injetados não chegam ao app no emulador")
    fun testeAoVivoMostraOBotaoApertado() = comTela { cenario ->
        tecla(KeyEvent.KEYCODE_BUTTON_A, true)
        cenario.onActivity { a ->
            val t = a.findViewById<TextView>(R.id.teste_controle).text.toString()
            assertTrue(t, t.startsWith("apertados: ✕ (Selecionar)"))
        }
        tecla(KeyEvent.KEYCODE_BUTTON_A, false)
        cenario.onActivity { a ->
            val t = a.findViewById<TextView>(R.id.teste_controle).text.toString()
            assertTrue(t, t.startsWith("apertados: nenhum"))
        }
        // Sem ação esperando, apertar um botão não muda o mapeamento.
        assertEquals(MapeamentoControle(), config.mapeamentoControle)
    }
}
