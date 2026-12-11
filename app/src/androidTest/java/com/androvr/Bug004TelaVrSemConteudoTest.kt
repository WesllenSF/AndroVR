package com.androvr

import android.view.WindowManager
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

/**
 * BUG-004: TelaVr.aplicar() fechava o app quando chamada antes do setContentView (janela ainda
 * sem DecorView). Tem que funcionar numa atividade sem conteúdo nenhum.
 */
@RunWith(AndroidJUnit4::class)
class Bug004TelaVrSemConteudoTest {
    @Test
    fun aplicarAntesDoConteudoNaoFechaOApp() {
        ActivityScenario.launch(AtividadeTesteSemConteudo::class.java).use { cenario ->
            cenario.onActivity { a ->
                val flags = a.window.attributes.flags
                assertTrue(flags and WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON != 0)
            }
        }
    }
}
