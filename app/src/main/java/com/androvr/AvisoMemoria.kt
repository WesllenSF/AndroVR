package com.androvr

import android.app.Activity
import android.app.AlertDialog
import com.androvr.core.DecisaoMemoria
import com.androvr.core.MemoriaAparelho

/**
 * Antes de ligar um recurso pesado, aplica a regra de memória ([MemoriaAparelho]): com RAM
 * suficiente liga direto; senão mostra um aviso e só liga se o usuário escolher "Ligar mesmo assim".
 */
object AvisoMemoria {
    /**
     * Liga [recurso] (chama [ligar]) respeitando a regra de memória. Devolve o aviso aberto, ou
     * null quando ligou direto.
     */
    fun ligarRecurso(
        atividade: Activity,
        recurso: String,
        exigeGb: Int,
        memoria: MemoriaAparelho = MemoriaAparelho.doAparelho(atividade),
        ligar: () -> Unit,
    ): AlertDialog? {
        if (memoria.decidir(exigeGb) == DecisaoMemoria.LIBERADO) {
            ligar()
            return null
        }
        return AlertDialog.Builder(atividade)
            .setTitle("Pouca memória para este recurso")
            .setMessage(memoria.mensagemAviso(recurso, exigeGb))
            .setNegativeButton("Cancelar", null)
            .setPositiveButton("Ligar mesmo assim") { _, _ -> ligar() }
            .show()
    }
}
