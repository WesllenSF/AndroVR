package com.androvr

import android.app.Activity
import android.graphics.Typeface
import android.os.Bundle
import android.util.TypedValue
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import android.widget.Button
import android.widget.LinearLayout
import android.widget.RadioButton
import android.widget.RadioGroup
import android.widget.ScrollView
import android.widget.Switch
import android.widget.TextView
import java.util.Locale

/**
 * Tela de configurações, usada com o celular fora do óculos (vertical). Aberta pela engrenagem
 * da tela VR. Tem o painel de diagnóstico e o controle (tarefa 1.1.3): nomes PlayStation/Xbox,
 * qual botão faz cada ação (tocar na ação e apertar o botão novo) e um teste ao vivo do
 * joystick. O botão de "Voltar" do controle (padrão ◯) ou o voltar do celular fecham a tela. O menu completo vem na tarefa 2.5.1.
 */
class ConfiguracoesActivity : Activity() {
    private lateinit var config: Configuracoes
    private var mapeamento = MapeamentoControle()
    private var estilo = EstiloControle.PLAYSTATION

    /** Joystick lido só nesta tela, para o teste ao vivo e para escolher botões. */
    val controle = EstadoControle()

    /** Ação esperando o botão novo; null quando nenhuma. */
    var aguardandoBotao: AcaoControle? = null
        private set

    private val botoesAcao = mutableMapOf<AcaoControle, Button>()
    private lateinit var testeControle: TextView

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        title = "Configurações"
        config = Configuracoes(this)
        mapeamento = config.mapeamentoControle
        estilo = config.estiloControle
        val margem = dp(16)

        val chave = Switch(this).apply {
            id = R.id.chave_painel_diagnostico
            text = "Painel de diagnóstico"
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 18f)
            isChecked = config.painelDiagnostico
            setOnCheckedChangeListener { _, ligado -> config.painelDiagnostico = ligado }
        }
        val chaveLente = Switch(this).apply {
            id = R.id.chave_correcao_lente
            text = "Correção da curvatura da lente"
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 18f)
            isChecked = config.correcaoLente
            setOnCheckedChangeListener { _, ligada -> config.correcaoLente = ligada }
        }
        val estilos = RadioGroup(this).apply {
            orientation = RadioGroup.HORIZONTAL
            addView(RadioButton(this@ConfiguracoesActivity).apply {
                id = R.id.estilo_playstation; text = "PlayStation"
            })
            addView(RadioButton(this@ConfiguracoesActivity).apply {
                id = R.id.estilo_xbox; text = "Xbox"
            })
            check(if (estilo == EstiloControle.XBOX) R.id.estilo_xbox else R.id.estilo_playstation)
            setOnCheckedChangeListener { _, marcado ->
                estilo = if (marcado == R.id.estilo_xbox) EstiloControle.XBOX else EstiloControle.PLAYSTATION
                config.estiloControle = estilo
                atualizarTextos()
            }
        }
        for (acao in AcaoControle.entries) {
            botoesAcao[acao] = Button(this).apply {
                tag = "mapear_${acao.name}"
                isAllCaps = false
                setOnClickListener {
                    aguardandoBotao = if (aguardandoBotao == acao) null else acao
                    atualizarTextos()
                }
            }
        }
        val restaurar = Button(this).apply {
            id = R.id.botao_restaurar_controle
            text = "Restaurar botões padrão"
            isAllCaps = false
            setOnClickListener {
                mapeamento = MapeamentoControle()
                config.mapeamentoControle = mapeamento
                aguardandoBotao = null
                atualizarTextos()
            }
        }
        testeControle = TextView(this).apply {
            id = R.id.teste_controle
            typeface = Typeface.MONOSPACE
            setPadding(0, dp(8), 0, 0)
        }
        controle.aoMudarBotao = { botao, apertou -> if (apertou) escolher(botao) }

        setContentView(ScrollView(this).apply {
            addView(LinearLayout(this@ConfiguracoesActivity).apply {
                orientation = LinearLayout.VERTICAL
                setPadding(margem, margem, margem, margem)
                addView(chave)
                addView(texto("Mostra no alto da tela VR: quadros por segundo, tempo de quadro, " +
                    "temperatura, bateria e memória.", suave = true))
                addView(chaveLente.apply { setPadding(0, dp(16), 0, 0) })
                addView(texto("Curva a imagem ao contrário da lente do óculos, para tirar o efeito " +
                    "\"abaloado\". Usa a medida padrão até a calibração.", suave = true))
                addView(titulo("Controle"))
                addView(texto("Nomes dos botões:"))
                addView(estilos)
                addView(texto("Toque numa ação e aperte o botão novo no controle. Para sair, aperte o botão de voltar.", suave = true))
                botoesAcao.values.forEach { addView(it) }
                addView(restaurar)
                addView(titulo("Teste do controle"))
                addView(testeControle)
            })
        })
        atualizarTextos()
    }

    /**
     * Botão apertado: se uma ação espera botão novo, ela fica com ele (e é salva); senão, o
     * botão da ação "Voltar" (padrão ◯) fecha a tela (BUG-011).
     */
    private fun escolher(botao: BotaoControle) {
        val acao = aguardandoBotao ?: run {
            if (mapeamento.acaoAoApertar(botao) == AcaoControle.VOLTAR) finish()
            return
        }
        mapeamento.atribuir(acao, botao)
        config.mapeamentoControle = mapeamento
        aguardandoBotao = null
    }

    private fun atualizarTextos() {
        for ((acao, botao) in botoesAcao) {
            botao.text = if (aguardandoBotao == acao) {
                "${acao.nome}: aperte o botão novo…"
            } else {
                "${acao.nome}: ${MapeamentoControle.nome(mapeamento.botao(acao), estilo)}"
            }
        }
        testeControle.text = textoTeste()
    }

    /** Teste ao vivo: botões apertados, analógicos e gatilhos (e a ação que cada botão faz). */
    fun textoTeste(): String {
        val apertados = controle.pressionados.sortedBy { it.ordinal }.joinToString(" ") { b ->
            val acao = mapeamento.acaoAoApertar(b) ?: mapeamento.acaoAoSegurar(b)
            MapeamentoControle.nome(b, estilo) + (acao?.let { " (${it.nome.substringBefore(" (")})" } ?: "")
        }.ifEmpty { "nenhum" }
        val (l2, r2) = if (estilo == EstiloControle.XBOX) "LT" to "RT" else "L2" to "R2"
        return String.format(
            Locale.ROOT, "apertados: %s\nanalógico esq: %+.2f %+.2f\nanalógico dir: %+.2f %+.2f\n" +
                "gatilhos: %s %.2f  %s %.2f",
            apertados, controle.esquerdo.x, controle.esquerdo.y, controle.direito.x, controle.direito.y,
            l2, controle.gatilhoEsq, r2, controle.gatilhoDir,
        )
    }

    override fun dispatchKeyEvent(evento: KeyEvent): Boolean {
        if (EntradaControle.ehDoControle(evento) &&
            (evento.action == KeyEvent.ACTION_DOWN || evento.action == KeyEvent.ACTION_UP)
        ) {
            // Como na tela VR: o "voltar" de alguns controles é o ◯/B.
            val codigo = if (evento.keyCode == KeyEvent.KEYCODE_BACK) KeyEvent.KEYCODE_BUTTON_B else evento.keyCode
            if (evento.repeatCount == 0 && controle.tecla(codigo, evento.action == KeyEvent.ACTION_DOWN)) {
                atualizarTextos()
                return true
            }
            if (EstadoControle.botaoDaTecla(codigo) != null) return true  // repetição de tecla segurada
        }
        return super.dispatchKeyEvent(evento)
    }

    override fun dispatchGenericMotionEvent(evento: MotionEvent): Boolean {
        if (evento.isFromSource(InputDevice.SOURCE_JOYSTICK) && evento.actionMasked == MotionEvent.ACTION_MOVE) {
            controle.eixos { evento.getAxisValue(it) }
            atualizarTextos()
            return true
        }
        return super.dispatchGenericMotionEvent(evento)
    }

    override fun onPause() {
        controle.soltarTudo()
        super.onPause()
    }

    private fun titulo(t: String) = TextView(this).apply {
        text = t
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 20f)
        setTypeface(typeface, Typeface.BOLD)
        setPadding(0, dp(24), 0, dp(4))
    }

    private fun texto(t: String, suave: Boolean = false) = TextView(this).apply {
        text = t
        if (suave) alpha = 0.7f
        setPadding(0, dp(4), 0, 0)
    }

    private fun dp(valor: Int) =
        TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, valor.toFloat(), resources.displayMetrics).toInt()
}
