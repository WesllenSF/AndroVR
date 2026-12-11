package com.androvr

import android.widget.TextView
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

/**
 * BUG-001: o app fechava ao abrir porque o Cardboard SDK recebia um contexto sem tela
 * associada (applicationContext). A tela inicial precisa abrir e mostrar o campo de visão.
 */
@RunWith(AndroidJUnit4::class)
class Bug001CardboardContextoTest {
    @Test
    fun telaInicialAbreEMostraCampoDeVisaoDoCardboard() {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            cenario.onActivity { atividade ->
                val texto = (atividade.window.decorView
                    .findViewById<android.view.ViewGroup>(android.R.id.content)
                    .getChildAt(0) as TextView).text.toString()
                assertTrue("texto da tela: $texto", texto.contains("Cardboard FOV:"))
                assertTrue("teste do Cardboard deu erro: $texto", !texto.contains("erro"))
            }
        }
    }
}
