package com.androvr

import android.content.Context

/**
 * Configurações salvas do app. Por enquanto só o painel de diagnóstico; o menu completo vem
 * na tarefa 2.5.1.
 */
class Configuracoes(contexto: Context) {
    private val prefs = contexto.getSharedPreferences(ARQUIVO, Context.MODE_PRIVATE)

    /** Painel de diagnóstico no alto da tela VR (padrão: desligado, decisão de 2026-12-14). */
    var painelDiagnostico: Boolean
        get() = prefs.getBoolean(CHAVE_PAINEL, false)
        set(valor) = prefs.edit().putBoolean(CHAVE_PAINEL, valor).apply()

    /** Volta tudo ao padrão (usado nos testes). */
    fun limpar() = prefs.edit().clear().commit()

    private companion object {
        const val ARQUIVO = "configuracoes"
        const val CHAVE_PAINEL = "painel_diagnostico"
    }
}
