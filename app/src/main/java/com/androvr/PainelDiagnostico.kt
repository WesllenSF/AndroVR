package com.androvr

import java.util.Locale

/** Medidas mostradas no painel de diagnóstico; null = o aparelho não informa. */
data class DadosDiagnostico(
    val qps: Double,
    val piorQuadroMs: Double,
    /** Temperatura da bateria em °C (a única que todo Android informa). */
    val temperaturaBateriaC: Double?,
    /** Estado térmico do sistema (PowerManager.THERMAL_STATUS_*, Android 10+). */
    val estadoTermico: Int?,
    val bateriaPorcento: Int?,
    val carregando: Boolean,
    /** Memória em uso pelo app (residente), em MB. */
    val memoriaAppMb: Long?,
    /** Memória livre no aparelho, em MB. */
    val memoriaLivreMb: Long,
    val memoriaTotalGb: Int,
)

/**
 * Texto do painel de diagnóstico (tarefa 0.4.8). Puro, sem Android, para ser testado no PC.
 * Três linhas curtas: desempenho, calor e bateria, memória.
 */
object PainelDiagnostico {
    fun texto(d: DadosDiagnostico): String {
        val quadroMedio = if (d.qps > 0) 1000.0 / d.qps else null
        val desempenho = buildString {
            append(f("%.0f qps", d.qps))
            append(" | quadro médio ").append(quadroMedio?.let { f("%.1f ms", it) } ?: "—")
            append(" | pior ").append(f("%.1f ms", d.piorQuadroMs))
        }
        val calor = buildString {
            append("temperatura ")
            append(d.temperaturaBateriaC?.let { f("%.1f °C", it) } ?: "—")
            d.estadoTermico?.let { append(" (").append(nomeEstadoTermico(it)).append(")") }
            append(" | bateria ").append(d.bateriaPorcento?.let { "$it%" } ?: "—")
            if (d.carregando) append(" carregando")
        }
        val memoria = buildString {
            append("memória: app ").append(d.memoriaAppMb?.let { "$it MB" } ?: "—")
            append(" | livre ").append(f("%.1f", d.memoriaLivreMb / 1024.0))
            append(" de ${d.memoriaTotalGb} GB")
        }
        return "$desempenho\n$calor\n$memoria"
    }

    /** Linha do joystick (tarefa 1.1.2): nome, botões apertados e analógicos. */
    fun linhaControle(nome: String, c: EstadoControle): String {
        val botoes = c.pressionados.sortedBy { it.ordinal }.joinToString(" ") { it.name.lowercase() }
        return "controle: $nome | " + (if (botoes.isEmpty()) "nenhum botão" else botoes) +
            " | esq " + f("%+.2f", c.esquerdo.x.toDouble()) + " " + f("%+.2f", c.esquerdo.y.toDouble()) +
            " | dir " + f("%+.2f", c.direito.x.toDouble()) + " " + f("%+.2f", c.direito.y.toDouble())
    }

    /** Nome do estado térmico (valores de PowerManager.THERMAL_STATUS_*). */
    fun nomeEstadoTermico(estado: Int): String = when (estado) {
        0 -> "normal"
        1 -> "morno"
        2 -> "quente"
        3 -> "muito quente"
        4 -> "crítico"
        5 -> "emergência"
        6 -> "desligando"
        else -> "desconhecido"
    }

    private fun f(formato: String, valor: Double) = String.format(Locale.ROOT, formato, valor)
}
