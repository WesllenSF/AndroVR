package com.androvr

import android.os.Build
import android.os.Debug
import android.util.Log
import androidx.test.core.app.ActivityScenario
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import com.androvr.core.Renderizador
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test
import org.junit.runner.RunWith
import java.util.Locale

/**
 * Tarefa 0.5.3: memória do app base com a cena VR rodando (meta: < 350 MB).
 *
 * Mede a memória proporcional (PSS) do processo, que inclui a parte gráfica. Os testes rodam no
 * mesmo processo do app, então o valor inclui também o executor de testes (uns 10 a 20 MB): é
 * um pouco maior que o do app sozinho (`adb shell dumpsys meminfo com.androvr`).
 * Resultado no log: `adb logcat -d -s AndroVR-Medicao`
 */
@RunWith(AndroidJUnit4::class)
class MemoriaAppTest {
    @Before
    fun painelDesligado() {
        Configuracoes(InstrumentationRegistry.getInstrumentation().targetContext).limpar()
    }

    @Test
    fun appBaseCabeNaMetaDeMemoria() {
        ActivityScenario.launch(MainActivity::class.java).use { cenario ->
            lateinit var r: Renderizador
            cenario.onActivity { r = it.renderizador }
            val fim = System.currentTimeMillis() + 5000
            while (r.info().quadros < 10 && System.currentTimeMillis() < fim) Thread.sleep(50)
            Thread.sleep(5000)  // cena rodando, rastreamento ligado: memória estabilizada

            val m = Debug.MemoryInfo().also { Debug.getMemoryInfo(it) }
            fun mb(chave: String) = (m.getMemoryStat(chave)?.toLongOrNull() ?: 0) / 1024.0
            val total = m.totalPss / 1024.0
            Log.i(
                "AndroVR-Medicao",
                String.format(
                    Locale.ROOT,
                    "%s | memória (PSS) %.1f MB: java %.1f, nativa %.1f, gráfica %.1f, código %.1f, " +
                        "pilha %.1f, outros %.1f (meta < 350 MB)",
                    Build.MODEL, total, mb("summary.java-heap"), mb("summary.native-heap"),
                    mb("summary.graphics"), mb("summary.code"), mb("summary.stack"),
                    mb("summary.private-other") + mb("summary.system"),
                ),
            )
            assertTrue("memória do app %.1f MB passou da meta de 350 MB".format(total), total < 350.0)
        }
    }
}
