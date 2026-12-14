package com.androvr

import android.os.SystemClock
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import androidx.lifecycle.Lifecycle
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

/**
 * Tarefa 1.1.2: leitura do joystick na tela VR. Os eventos são injetados no sistema com a
 * origem de um controle (como chegariam de um controle Bluetooth/USB de verdade).
 */
@RunWith(AndroidJUnit4::class)
class ControleTest {
    private val instrumentacao = InstrumentationRegistry.getInstrumentation()

    private fun injetar(evento: android.view.InputEvent) {
        assertTrue("evento não injetado", instrumentacao.uiAutomation.injectInputEvent(evento, true))
        instrumentacao.waitForIdleSync()
    }

    private fun tecla(codigo: Int, apertou: Boolean) {
        val agora = SystemClock.uptimeMillis()
        injetar(
            KeyEvent(
                agora, agora, if (apertou) KeyEvent.ACTION_DOWN else KeyEvent.ACTION_UP, codigo, 0, 0,
                0, 0, 0, InputDevice.SOURCE_GAMEPAD,
            ),
        )
    }

    private fun eixos(vararg valores: Pair<Int, Float>) {
        val agora = SystemClock.uptimeMillis()
        val propriedades = arrayOf(MotionEvent.PointerProperties().apply { id = 0 })
        val coordenadas = arrayOf(MotionEvent.PointerCoords().apply {
            valores.forEach { (eixo, valor) -> setAxisValue(eixo, valor) }
        })
        val evento = MotionEvent.obtain(
            agora, agora, MotionEvent.ACTION_MOVE, 1, propriedades, coordenadas, 0, 0, 1f, 1f, 0, 0,
            InputDevice.SOURCE_JOYSTICK, 0,
        )
        injetar(evento)
        evento.recycle()
    }

    private fun comAtividade(bloco: (ActivityScenario<MainActivity>, MainActivity) -> Unit) {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            lateinit var a: MainActivity
            cenario.onActivity { a = it }
            instrumentacao.waitForIdleSync()
            bloco(cenario, a)
        }
    }

    private fun apertados(cenario: ActivityScenario<MainActivity>): Set<BotaoControle> {
        var b = emptySet<BotaoControle>()
        cenario.onActivity { b = it.controle.pressionados }
        return b
    }

    @Test
    fun botaoDoControleChegaAoApp() = comAtividade { cenario, _ ->
        tecla(KeyEvent.KEYCODE_BUTTON_A, true)
        tecla(KeyEvent.KEYCODE_BUTTON_R1, true)
        assertEquals(setOf(BotaoControle.A, BotaoControle.R1), apertados(cenario))
        tecla(KeyEvent.KEYCODE_BUTTON_A, false)
        tecla(KeyEvent.KEYCODE_BUTTON_R1, false)
        assertTrue(apertados(cenario).isEmpty())
    }

    @Test
    fun botaoBEVoltarDoControleNaoFechamOApp() = comAtividade { cenario, _ ->
        tecla(KeyEvent.KEYCODE_BUTTON_B, true)
        tecla(KeyEvent.KEYCODE_BUTTON_B, false)
        tecla(KeyEvent.KEYCODE_BACK, true)  // controles que mandam "voltar" no lugar do B
        assertEquals(setOf(BotaoControle.B), apertados(cenario))
        tecla(KeyEvent.KEYCODE_BACK, false)
        Thread.sleep(500)
        assertEquals(Lifecycle.State.RESUMED, cenario.state)
        cenario.onActivity { assertFalse("o app foi fechado", it.isFinishing) }
    }

    @Test
    fun analogicosSetasEGatilhosChegamAoApp() = comAtividade { cenario, _ ->
        eixos(
            MotionEvent.AXIS_X to 1f, MotionEvent.AXIS_RZ to -1f, MotionEvent.AXIS_HAT_X to 1f,
            MotionEvent.AXIS_LTRIGGER to 0.9f,
        )
        cenario.onActivity { a ->
            assertEquals(1f, a.controle.esquerdo.x, 1e-4f)
            assertEquals(-1f, a.controle.direito.y, 1e-4f)
            assertEquals(0.9f, a.controle.gatilhoEsq, 1e-4f)
            assertEquals(setOf(BotaoControle.DIREITA, BotaoControle.L2), a.controle.pressionados)
        }
        eixos()  // tudo solto
        cenario.onActivity { a ->
            assertEquals(Analogico(), a.controle.esquerdo)
            assertTrue(a.controle.pressionados.isEmpty())
        }
    }
}
