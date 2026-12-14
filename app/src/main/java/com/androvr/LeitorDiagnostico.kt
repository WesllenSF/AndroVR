package com.androvr

import android.app.ActivityManager
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.os.BatteryManager
import android.os.Build
import android.os.PowerManager
import android.system.Os
import android.system.OsConstants
import com.androvr.core.InfoRenderizador
import com.androvr.core.MemoriaAparelho
import java.io.File

/**
 * Lê do aparelho as medidas do painel de diagnóstico. Tudo aqui é barato (leituras do sistema
 * sem esperar), para poder rodar a cada meio segundo sem pesar nos quadros.
 */
class LeitorDiagnostico(private val contexto: Context) {
    private val atividades = contexto.getSystemService(ActivityManager::class.java)
    private val energia = contexto.getSystemService(PowerManager::class.java)
    private val memoriaTotalGb = MemoriaAparelho.doAparelho(contexto).gbNominais
    private val tamanhoPagina = Os.sysconf(OsConstants._SC_PAGESIZE)

    fun ler(info: InfoRenderizador): DadosDiagnostico {
        // Mensagem fixa do sistema com o último estado da bateria (não registra receptor).
        val bateria = contexto.registerReceiver(null, IntentFilter(Intent.ACTION_BATTERY_CHANGED))
        val temperatura = bateria?.getIntExtra(BatteryManager.EXTRA_TEMPERATURE, Int.MIN_VALUE)
            ?.takeIf { it != Int.MIN_VALUE }?.let { it / 10.0 }
        val nivel = bateria?.getIntExtra(BatteryManager.EXTRA_LEVEL, -1) ?: -1
        val escala = bateria?.getIntExtra(BatteryManager.EXTRA_SCALE, -1) ?: -1
        val status = bateria?.getIntExtra(BatteryManager.EXTRA_STATUS, -1) ?: -1
        val memoria = ActivityManager.MemoryInfo().also { atividades.getMemoryInfo(it) }
        return DadosDiagnostico(
            qps = info.qps,
            piorQuadroMs = info.piorQuadroMs,
            temperaturaBateriaC = temperatura,
            estadoTermico = if (Build.VERSION.SDK_INT >= 29) energia?.currentThermalStatus else null,
            bateriaPorcento = if (nivel >= 0 && escala > 0) nivel * 100 / escala else null,
            carregando = status == BatteryManager.BATTERY_STATUS_CHARGING ||
                status == BatteryManager.BATTERY_STATUS_FULL,
            memoriaAppMb = memoriaResidenteMb(),
            memoriaLivreMb = memoria.availMem / (1024 * 1024),
            memoriaTotalGb = memoriaTotalGb,
        )
    }

    /** Memória residente do app, de /proc/self/statm (segundo campo, em páginas). */
    private fun memoriaResidenteMb(): Long? = try {
        val paginas = File("/proc/self/statm").readText().trim().split(' ')[1].toLong()
        paginas * tamanhoPagina / (1024 * 1024)
    } catch (e: Exception) {
        null
    }
}
