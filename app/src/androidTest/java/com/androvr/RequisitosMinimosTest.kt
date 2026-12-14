package com.androvr

import android.app.AlertDialog
import androidx.lifecycle.Lifecycle
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

/** Tarefa 0.4.6: requisitos mínimos conferidos na abertura, com aviso e escolha do usuário. */
@RunWith(AndroidJUnit4::class)
class RequisitosMinimosTest {
    private val padrao = MainActivity.lerRequisitos

    @After
    fun restaurar() {
        MainActivity.lerRequisitos = padrao
    }

    private fun semGiroscopio() {
        MainActivity.lerRequisitos = { RequisitosMinimos(34, 0x00030002, temGiroscopio = false) }
    }

    @Test
    fun esteAparelhoAtendeAosRequisitos() {
        val contexto = InstrumentationRegistry.getInstrumentation().targetContext
        val r = RequisitosMinimos.doAparelho(contexto)
        assertEquals("faltas neste aparelho", emptyList<String>(), r.faltas())
    }

    @Test
    fun aparelhoQueAtendeAbreSemAviso() {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            cenario.onActivity { assertNull(it.avisoRequisitos) }
        }
    }

    @Test
    fun faltaDeRequisitoMostraAviso() {
        semGiroscopio()
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            cenario.onActivity { a ->
                val aviso = a.avisoRequisitos
                assertNotNull("sem aviso", aviso)
                assertTrue(aviso!!.isShowing)
            }
        }
    }

    @Test
    fun continuarFechaOAvisoEMantemOApp() {
        semGiroscopio()
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            cenario.onActivity { a ->
                a.avisoRequisitos!!.getButton(AlertDialog.BUTTON_POSITIVE).performClick()
            }
            InstrumentationRegistry.getInstrumentation().waitForIdleSync()
            cenario.onActivity { a ->
                assertFalse("aviso continuou aberto", a.avisoRequisitos!!.isShowing)
                assertFalse("app fechou", a.isFinishing)
            }
        }
    }

    @Test
    fun fecharEncerraOApp() {
        semGiroscopio()
        val cenario = ActivityScenario.launch(MainActivity::class.java)
        cenario.onActivity { a ->
            a.avisoRequisitos!!.getButton(AlertDialog.BUTTON_NEGATIVE).performClick()
        }
        val fim = System.currentTimeMillis() + 5000
        while (cenario.state != Lifecycle.State.DESTROYED && System.currentTimeMillis() < fim) {
            Thread.sleep(50)
        }
        assertEquals(Lifecycle.State.DESTROYED, cenario.state)
        cenario.close()
    }
}
