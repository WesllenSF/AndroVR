package com.androvr

import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.Assert.assertFalse
import org.junit.Assume.assumeTrue
import org.junit.Test
import org.junit.runner.RunWith

/**
 * BUG-007: no MIUI, a permissão "Exibir janelas pop-up ao executar em segundo plano"
 * (MIUIOP 10021) vem negada a cada instalação e o MIUI descarta, sem erro, a abertura da tela
 * pelos testes: eles ficavam parados para sempre. O executor de testes tem que liberá-la.
 */
@RunWith(AndroidJUnit4::class)
class Bug007MiuiSegundoPlanoTest {
    @Test
    fun noMiuiAberturaEmSegundoPlanoEstaLiberada() {
        val instrumentacao = InstrumentationRegistry.getInstrumentation()
        val miui = instrumentacao.comandoShell("getprop ro.miui.ui.version.name")
        assumeTrue("não é MIUI", miui.isNotEmpty())
        val pacote = instrumentacao.targetContext.packageName
        // Com a "Otimização MIUI" desligada a operação nem existe ("No operations."): sem trava.
        // Com ela ligada, aparece "ignore" ou "deny" até o executor de testes liberar.
        val estado = instrumentacao.comandoShell("appops get $pacote 10021")
        assertFalse("MIUIOP 10021 negada: $estado", Regex("ignore|deny").containsMatchIn(estado))
    }
}
