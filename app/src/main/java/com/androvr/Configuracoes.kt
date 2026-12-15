package com.androvr

import android.content.Context

/**
 * Configurações salvas do app: painel de diagnóstico, correção da lente e controle.
 * O menu completo vem na tarefa 2.5.1.
 */
class Configuracoes(contexto: Context) {
    private val prefs = contexto.getSharedPreferences(ARQUIVO, Context.MODE_PRIVATE)

    /** Painel de diagnóstico no alto da tela VR (padrão: desligado, decisão de 2026-12-14). */
    var painelDiagnostico: Boolean
        get() = prefs.getBoolean(CHAVE_PAINEL, false)
        set(valor) = prefs.edit().putBoolean(CHAVE_PAINEL, valor).apply()

    /** Correção da curvatura da lente (tarefa 1.2.2; padrão: desligada, decisão de 2026-12-14). */
    var correcaoLente: Boolean
        get() = prefs.getBoolean(CHAVE_CORRECAO_LENTE, false)
        set(valor) = prefs.edit().putBoolean(CHAVE_CORRECAO_LENTE, valor).apply()

    /** Qual botão do joystick faz cada ação (tarefa 1.1.3). */
    var mapeamentoControle: MapeamentoControle
        get() = MapeamentoControle.deTexto(prefs.getString(CHAVE_MAPEAMENTO, null))
        set(valor) = prefs.edit().putString(CHAVE_MAPEAMENTO, valor.paraTexto()).apply()

    /** Nomes dos botões: PlayStation (padrão, decisão do usuário) ou Xbox. */
    var estiloControle: EstiloControle
        get() = EstiloControle.entries.firstOrNull { it.name == prefs.getString(CHAVE_ESTILO, null) }
            ?: EstiloControle.PLAYSTATION
        set(valor) = prefs.edit().putString(CHAVE_ESTILO, valor.name).apply()

    /** Volta tudo ao padrão (usado nos testes). */
    fun limpar() = prefs.edit().clear().commit()

    private companion object {
        const val ARQUIVO = "configuracoes"
        const val CHAVE_PAINEL = "painel_diagnostico"
        const val CHAVE_MAPEAMENTO = "mapeamento_controle"
        const val CHAVE_CORRECAO_LENTE = "correcao_lente"
        const val CHAVE_ESTILO = "estilo_controle"
    }
}
