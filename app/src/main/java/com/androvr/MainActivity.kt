package com.androvr

import android.app.Activity
import android.app.AlertDialog
import android.content.Intent
import android.graphics.Color
import android.hardware.input.InputManager
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.Process
import android.os.SystemClock
import android.util.Log
import android.view.Gravity
import android.view.InputDevice
import android.view.InputEvent
import android.view.KeyEvent
import android.view.MotionEvent
import android.view.SurfaceView
import android.view.View
import android.widget.FrameLayout
import android.widget.ImageButton
import android.widget.ImageView
import android.widget.TextView
import com.androvr.core.MemoriaAparelho
import com.androvr.core.Nucleo
import com.androvr.core.Renderizador
import java.util.Locale

/**
 * Tela provisória da fase 0: desenho OpenGL ES em C++ ocupando a tela inteira; por cima, o
 * painel de diagnóstico (se ligado nas configurações) e a engrenagem que abre as configurações.
 * Segurar o toque na tela por 1 s (ou o botão do joystick escolhido, padrão Options) recentraliza
 * a visão. Na abertura, confere
 * os requisitos mínimos do aparelho e avisa se faltar algo.
 */
class MainActivity : Activity() {
    val renderizador = Renderizador()
    private lateinit var texto: TextView
    private lateinit var resumoInicial: String
    private val atualizador = Handler(Looper.getMainLooper())
    private val toqueLongo = ToqueLongo(1000)
    private var avisoRecentralizadoAteMs = 0L
    private lateinit var leitorDiagnostico: LeitorDiagnostico

    /** Painel de diagnóstico ligado nas configurações (lido ao voltar para a tela). */
    var painelLigado = false
        private set

    /**
     * Atualiza o texto do alto a cada meio segundo: com o painel ligado, mostra o diagnóstico
     * completo; desligado, o texto fica escondido, exceto no aviso curto de recentralizar.
     */
    private val atualizarTexto = object : Runnable {
        override fun run() {
            registrarAbertura()
            val recentralizou = SystemClock.uptimeMillis() < avisoRecentralizadoAteMs
            if (painelLigado) {
                val i = renderizador.info()
                val rastreamento = when {
                    recentralizou -> "visão recentralizada"
                    i.rastreamentoAtivo -> "3DoF"
                    else -> "sem rastreamento"
                }
                texto.text = resumoInicial + String.format(
                    Locale.ROOT, "\nOpenGL ES %d.%d | %s | %s | %s\n",
                    i.glMaior, i.glMenor, i.modoAtivo.name.lowercase(), i.placa, rastreamento,
                ) + PainelDiagnostico.texto(leitorDiagnostico.ler(i)) +
                    (nomeControle?.let { "\n" + PainelDiagnostico.linhaControle(it, controle) } ?: "")
                texto.visibility = View.VISIBLE
            } else if (recentralizou) {
                texto.text = "visão recentralizada"
                texto.visibility = View.VISIBLE
            } else {
                texto.visibility = View.GONE
            }
            atualizador.postDelayed(this, 500)
        }
    }
    private val verificarToqueLongo = Runnable {
        if (toqueLongo.verificar(SystemClock.uptimeMillis())) recentralizar()
    }

    /** A direção para onde a cabeça olha agora vira a frente (com um aviso curto no texto). */
    fun recentralizar() {
        renderizador.recentralizar()
        avisoRecentralizadoAteMs = SystemClock.uptimeMillis() + 2000
        atualizador.removeCallbacks(atualizarTexto)
        atualizador.post(atualizarTexto)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        TelaVr.aplicar(this)
        Nucleo.iniciarCardboard(this)
        val tela = TelaVr.tamanhoReal(this)
        val fov = Nucleo.testeCardboard(tela.largura, tela.altura)
        Log.i("AndroVR", "Tela ${tela.largura} x ${tela.altura}; Cardboard FOV olho esquerdo: $fov")
        resumoInicial = "${getString(R.string.app_name)} | núcleo ${Nucleo.versao()} | " +
            "tela ${tela.largura} x ${tela.altura} | RAM ${MemoriaAparelho.doAparelho(this).gbNominais} GB | " +
            "Cardboard FOV: $fov"

        leitorDiagnostico = LeitorDiagnostico(this)
        val superficie = SurfaceView(this).apply {
            id = R.id.superficie_vr
            holder.addCallback(renderizador)
            setOnTouchListener { v, evento ->
                when (evento.actionMasked) {
                    MotionEvent.ACTION_DOWN -> {
                        toqueLongo.pressionar(evento.eventTime)
                        atualizador.postDelayed(verificarToqueLongo, toqueLongo.duracaoMs)
                    }
                    MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> {
                        toqueLongo.soltar()
                        atualizador.removeCallbacks(verificarToqueLongo)
                        if (evento.actionMasked == MotionEvent.ACTION_UP) v.performClick()
                    }
                }
                true
            }
        }
        texto = TextView(this).apply {
            id = R.id.texto_info
            text = resumoInicial
            textSize = 11f
            setTextColor(Color.WHITE)
            setBackgroundColor(0x80000000.toInt())
            gravity = Gravity.CENTER
            visibility = View.GONE  // só aparece com o painel ligado ou num aviso curto
        }
        // Engrenagem embaixo, no meio (entre os olhos, onde o Cardboard põe a dele): abre as
        // configurações com o celular fora do óculos.
        val tamanhoEngrenagem = (40 * resources.displayMetrics.density).toInt()
        val engrenagem = ImageButton(this).apply {
            id = R.id.botao_configuracoes
            setImageResource(R.drawable.ic_engrenagem)
            setBackgroundColor(Color.TRANSPARENT)
            scaleType = ImageView.ScaleType.FIT_CENTER
            alpha = 0.6f
            contentDescription = "Configurações"
            setOnClickListener {
                startActivity(Intent(this@MainActivity, ConfiguracoesActivity::class.java))
            }
        }
        // Texto pequeno no alto, para não cobrir o centro da visão de cada olho.
        setContentView(FrameLayout(this).apply {
            addView(superficie)
            addView(texto, FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP or Gravity.CENTER_HORIZONTAL,
            ))
            addView(engrenagem, FrameLayout.LayoutParams(
                tamanhoEngrenagem, tamanhoEngrenagem, Gravity.BOTTOM or Gravity.CENTER_HORIZONTAL,
            ))
        })
        verificarRequisitos()
    }

    /** Aviso aberto na abertura quando o aparelho não atende aos requisitos mínimos. */
    var avisoRequisitos: AlertDialog? = null
        private set

    /**
     * Confere os requisitos mínimos (tarefa 0.4.6). Se faltar algo, avisa e deixa o usuário
     * escolher entre fechar ou continuar (decisão do usuário, 2026-12-14); a cena já está sendo
     * preparada por trás do aviso.
     */
    private fun verificarRequisitos() {
        val faltas = lerRequisitos(this).faltas()
        if (faltas.isEmpty()) return
        Log.w("AndroVR", "requisitos mínimos: falta ${faltas.joinToString("; ")}")
        avisoRequisitos = AlertDialog.Builder(this)
            .setTitle("Aparelho abaixo do mínimo")
            .setMessage(RequisitosMinimos.mensagem(faltas))
            .setCancelable(false)
            .setNegativeButton("Fechar") { _, _ -> finish() }
            .setPositiveButton("Continuar mesmo assim", null)
            .show()
    }

    override fun onDestroy() {
        avisoRequisitos?.dismiss()
        renderizador.encerrar()
        super.onDestroy()
    }

    /** Estado do joystick (tarefa 1.1.2). */
    val controle = EstadoControle()

    /** Botões → ações, conforme o mapeamento salvo (tarefa 1.1.3; relido ao voltar para a tela). */
    private val interpretador = InterpretadorControle(MapeamentoControle())

    /** Última ação do joystick (para os testes; selecionar, voltar e menu ganham uso na fase 2). */
    @Volatile
    var ultimaAcao: AcaoControle? = null
        private set

    private val verificarSegurar = Runnable { verificarBotoesSegurados() }

    private fun verificarBotoesSegurados() {
        executar(interpretador.verificar(SystemClock.uptimeMillis()))
        atualizador.removeCallbacks(verificarSegurar)
        interpretador.proximaVerificacaoMs()?.let { atualizador.postAtTime(verificarSegurar, it) }
    }

    private fun executar(acoes: List<AcaoControle>) {
        for (acao in acoes) {
            Log.i("AndroVR", "controle: ${acao.name.lowercase()}")
            ultimaAcao = acao
            if (acao == AcaoControle.RECENTRALIZAR) recentralizar()
        }
    }

    init {
        controle.aoMudarBotao = { botao, apertou ->
            executar(interpretador.botao(botao, apertou, SystemClock.uptimeMillis()))
            verificarBotoesSegurados()
        }
    }

    /** Esquece os botões apertados sem disparar ações (app em segundo plano, controle desligado). */
    private fun soltarControle() {
        interpretador.soltarTudo()
        atualizador.removeCallbacks(verificarSegurar)
        controle.soltarTudo()
    }

    /** Nome do último joystick que mandou algo; null enquanto nenhum. */
    var nomeControle: String? = null
        private set

    private fun ehDoControle(evento: InputEvent): Boolean {
        val fontes = InputDevice.SOURCE_GAMEPAD or InputDevice.SOURCE_JOYSTICK
        return evento.isFromSource(InputDevice.SOURCE_GAMEPAD) ||
            evento.isFromSource(InputDevice.SOURCE_JOYSTICK) ||
            ((evento.device?.sources ?: 0) and fontes) != 0
    }

    override fun dispatchKeyEvent(evento: KeyEvent): Boolean {
        if (ehDoControle(evento) &&
            (evento.action == KeyEvent.ACTION_DOWN || evento.action == KeyEvent.ACTION_UP)
        ) {
            // Alguns controles mandam "voltar" no lugar do B; sem tratar, ele fecharia o app.
            val codigo = if (evento.keyCode == KeyEvent.KEYCODE_BACK) KeyEvent.KEYCODE_BUTTON_B else evento.keyCode
            if (controle.tecla(codigo, evento.action == KeyEvent.ACTION_DOWN)) {
                evento.device?.name?.let { nomeControle = it }
                return true
            }
        }
        return super.dispatchKeyEvent(evento)
    }

    override fun dispatchGenericMotionEvent(evento: MotionEvent): Boolean {
        if (evento.isFromSource(InputDevice.SOURCE_JOYSTICK) && evento.actionMasked == MotionEvent.ACTION_MOVE) {
            controle.eixos { evento.getAxisValue(it) }
            evento.device?.name?.let { nomeControle = it }
            return true
        }
        return super.dispatchGenericMotionEvent(evento)
    }

    /** Joystick desconectado: solta os botões que estavam apertados. */
    private val ouvinteControles = object : InputManager.InputDeviceListener {
        override fun onInputDeviceAdded(id: Int) = Unit
        override fun onInputDeviceChanged(id: Int) = Unit
        override fun onInputDeviceRemoved(id: Int) {
            soltarControle()
            nomeControle = null
        }
    }

    /**
     * Tempo de abertura (tarefa 0.5.4): do início do processo até o primeiro quadro da cena na
     * tela. Vai para o log uma vez por processo (etiqueta "AndroVR-Abertura"), lido pelo
     * scripts/medir-abertura.sh.
     */
    private fun registrarAbertura() {
        if (aberturaRegistrada) return
        val primeiro = renderizador.info().primeiroQuadroMs ?: return
        aberturaRegistrada = true
        val ms = primeiro - Process.getStartUptimeMillis()
        Log.i("AndroVR-Abertura", "abertura até a cena: $ms ms")
    }

    companion object {
        private var aberturaRegistrada = false

        /** Como ler os requisitos do aparelho; os testes trocam por um aparelho fictício. */
        @Volatile
        var lerRequisitos: (Activity) -> RequisitosMinimos = { RequisitosMinimos.doAparelho(it) }
    }

    override fun onResume() {
        super.onResume()
        val config = Configuracoes(this)
        painelLigado = config.painelDiagnostico
        interpretador.mapeamento = config.mapeamentoControle
        getSystemService(InputManager::class.java).registerInputDeviceListener(ouvinteControles, atualizador)
        renderizador.retomar()
        atualizador.post(atualizarTexto)
    }

    override fun onPause() {
        atualizador.removeCallbacks(atualizarTexto)
        atualizador.removeCallbacks(verificarToqueLongo)
        toqueLongo.soltar()
        getSystemService(InputManager::class.java).unregisterInputDeviceListener(ouvinteControles)
        soltarControle()  // os botões soltos com o app em segundo plano não chegam aqui
        renderizador.pausar()
        super.onPause()
    }

    override fun onWindowFocusChanged(temFoco: Boolean) {
        super.onWindowFocusChanged(temFoco)
        // Depois de um aviso ou de deslizar as barras, volta para a tela cheia.
        if (temFoco) TelaVr.aplicar(this)
    }
}
