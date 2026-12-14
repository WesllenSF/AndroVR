package com.androvr

import android.app.Activity
import android.os.Bundle
import android.util.TypedValue
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.Switch
import android.widget.TextView

/**
 * Tela de configurações, usada com o celular fora do óculos (vertical). Aberta pela engrenagem
 * da tela VR. Por enquanto só tem o painel de diagnóstico; o menu completo vem na tarefa 2.5.1.
 */
class ConfiguracoesActivity : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        title = "Configurações"
        val config = Configuracoes(this)
        val margem = dp(16)

        val chave = Switch(this).apply {
            id = R.id.chave_painel_diagnostico
            text = "Painel de diagnóstico"
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 18f)
            isChecked = config.painelDiagnostico
            setOnCheckedChangeListener { _, ligado -> config.painelDiagnostico = ligado }
        }
        val descricao = TextView(this).apply {
            text = "Mostra no alto da tela VR: quadros por segundo, tempo de quadro, " +
                "temperatura, bateria e memória."
            alpha = 0.7f
            setPadding(0, dp(4), 0, 0)
        }
        setContentView(ScrollView(this).apply {
            addView(LinearLayout(this@ConfiguracoesActivity).apply {
                orientation = LinearLayout.VERTICAL
                setPadding(margem, margem, margem, margem)
                addView(chave)
                addView(descricao)
            })
        })
    }

    private fun dp(valor: Int) =
        TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, valor.toFloat(), resources.displayMetrics).toInt()
}
