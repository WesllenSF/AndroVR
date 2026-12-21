package com.androvr

import android.app.Activity
import android.os.SystemClock
import android.view.InputDevice
import android.view.KeyCharacterMap
import android.view.KeyEvent
import androidx.lifecycle.Lifecycle
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith

/**
 * BUG-011: o gesto de voltar do celular (tecla "voltar" do teclado virtual do sistema) era
 * tomado como botão do controle e consumido, e o ◯ não saía das Configurações.
 */
@RunWith(AndroidJUnit4::class)
@PularNoEmulador("eventos injetados não chegam ao app no emulador")
class Bug011VoltarConfiguracoesTest {
    @get:Rule
    val emulador = RegraEmulador()

    private val instrumentacao = InstrumentationRegistry.getInstrumentation()
    private val config = Configuracoes(instrumentacao.targetContext)

    @Before
    @After
    fun voltarAoPadrao() {
        config.limpar()
    }

    /** Tecla apertada e solta; [doSistema]: como o gesto de voltar, senão como um controle. */
    private fun apertar(codigo: Int, doSistema: Boolean) {
        for (acao in listOf(KeyEvent.ACTION_DOWN, KeyEvent.ACTION_UP)) {
            val agora = SystemClock.uptimeMillis()
            val evento = if (doSistema) {
                KeyEvent(agora, agora, acao, codigo, 0, 0, KeyCharacterMap.VIRTUAL_KEYBOARD, 0,
                    KeyEvent.FLAG_FROM_SYSTEM, InputDevice.SOURCE_KEYBOARD)
            } else {
                KeyEvent(agora, agora, acao, codigo, 0, 0, 0, 0, 0, InputDevice.SOURCE_GAMEPAD)
            }
            assertTrue("evento não injetado", instrumentacao.uiAutomation.injectInputEvent(evento, true))
        }
        instrumentacao.waitForIdleSync()
    }

    private fun <A : Activity> fechou(cenario: ActivityScenario<A>): Boolean {
        val fim = SystemClock.uptimeMillis() + 3000
        while (SystemClock.uptimeMillis() < fim) {
            if (cenario.state == Lifecycle.State.DESTROYED) return true
            var terminando = false
            runCatching { cenario.onActivity { terminando = it.isFinishing } }
            if (terminando) return true
            Thread.sleep(100)
        }
        return false
    }

    @Test
    fun gestoDeVoltarFechaAsConfiguracoes() {
        ActivityScenario.launch(ConfiguracoesActivity::class.java).use { cenario ->
            instrumentacao.waitForIdleSync()
            apertar(KeyEvent.KEYCODE_BACK, doSistema = true)
            assertTrue("o gesto de voltar não fechou as Configurações", fechou(cenario))
        }
    }

    @Test
    fun bolinhaDoControleFechaAsConfiguracoes() {
        ActivityScenario.launch(ConfiguracoesActivity::class.java).use { cenario ->
            instrumentacao.waitForIdleSync()
            apertar(KeyEvent.KEYCODE_BUTTON_B, doSistema = false)  // ◯
            assertTrue("o ◯ não fechou as Configurações", fechou(cenario))
        }
    }

    @Test
    fun bolinhaEsperadaComoBotaoNovoNaoFecha() {
        ActivityScenario.launch(ConfiguracoesActivity::class.java).use { cenario ->
            instrumentacao.waitForIdleSync()
            cenario.onActivity { a ->
                a.window.decorView.findViewWithTag<android.view.View>("mapear_${AcaoControle.SELECIONAR.name}").performClick()
            }
            instrumentacao.waitForIdleSync()
            apertar(KeyEvent.KEYCODE_BUTTON_B, doSistema = false)  // ◯ vira o "selecionar"
            Thread.sleep(500)
            assertEquals(Lifecycle.State.RESUMED, cenario.state)
            assertEquals(BotaoControle.B, config.mapeamentoControle.botao(AcaoControle.SELECIONAR))
        }
    }

    @Test
    fun gestoDeVoltarFechaATelaVr() {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            instrumentacao.waitForIdleSync()
            apertar(KeyEvent.KEYCODE_BACK, doSistema = true)
            // No Android 12+, voltar na tela inicial do app só o manda para segundo plano.
            val fim = SystemClock.uptimeMillis() + 3000
            while (cenario.state == Lifecycle.State.RESUMED && SystemClock.uptimeMillis() < fim) Thread.sleep(100)
            assertTrue("o gesto de voltar não tirou a tela VR da frente", cenario.state != Lifecycle.State.RESUMED)
        }
    }
}
