package com.androvr.core

import android.app.ActivityManager
import android.content.Context
import kotlin.math.ceil

/**
 * Regra de memória do AndroVR (docs/PLANEJAMENTO.md):
 * - o app base funciona com 3 GB de RAM;
 * - um recurso pode exigir até 4 GB, nunca mais;
 * - se o aparelho tem menos RAM do que o recurso exige, avisa antes de ligar e o usuário decide
 *   (vale também abaixo de 3 GB: decisão do usuário, 2026-12-14).
 *
 * A decisão é pura (sem Android) para ser testada no PC; [doAparelho] lê o aparelho.
 */
data class MemoriaAparelho(val totalBytes: Long) {
    init {
        require(totalBytes > 0) { "memória total inválida: $totalBytes" }
    }

    /**
     * RAM nominal em GB, como o fabricante anuncia. O Android informa um pouco menos (o sistema
     * reserva uma parte: um aparelho de 4 GB mostra uns 3,7 GiB), então arredonda para cima,
     * com uma pequena folga para quem informa um pouco mais que o nominal.
     */
    val gbNominais: Int get() = ceil(totalBytes.toDouble() / GIB - FOLGA_GIB).toInt().coerceAtLeast(1)

    /** Pode ligar direto um recurso que exige [exigeGb], ou é preciso avisar antes? */
    fun decidir(exigeGb: Int): DecisaoMemoria {
        require(exigeGb in 1..MAXIMO_RECURSO_GB) {
            "recurso exige $exigeGb GB: a regra de memória permite no máximo $MAXIMO_RECURSO_GB GB"
        }
        return if (gbNominais >= exigeGb) DecisaoMemoria.LIBERADO else DecisaoMemoria.AVISAR
    }

    /** Texto do aviso antes de ligar [recurso], que exige [exigeGb]. */
    fun mensagemAviso(recurso: String, exigeGb: Int): String =
        "\"$recurso\" foi feito para aparelhos com $exigeGb GB de RAM ou mais, e este tem " +
            "$gbNominais GB. Ele pode deixar tudo lento ou fazer o app fechar.\n\nLigar mesmo assim?"

    companion object {
        /** O app base cabe nisto. */
        const val BASE_GB = 3
        /** Nenhum recurso pode exigir mais que isto. */
        const val MAXIMO_RECURSO_GB = 4

        private const val GIB = 1024.0 * 1024.0 * 1024.0
        private const val FOLGA_GIB = 0.05

        fun doAparelho(contexto: Context): MemoriaAparelho {
            val info = ActivityManager.MemoryInfo()
            contexto.getSystemService(ActivityManager::class.java).getMemoryInfo(info)
            return MemoriaAparelho(info.totalMem)
        }
    }
}

enum class DecisaoMemoria {
    /** O aparelho tem a RAM que o recurso exige. */
    LIBERADO,
    /** Falta RAM: avisar e deixar o usuário decidir. */
    AVISAR,
}
