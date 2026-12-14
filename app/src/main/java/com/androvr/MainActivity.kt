package com.androvr

import android.app.Activity
import android.app.AlertDialog
import android.graphics.Color
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.SystemClock
import android.util.Log
import android.view.Gravity
import android.view.MotionEvent
import android.view.SurfaceView
import android.widget.FrameLayout
import android.widget.TextView
import com.androvr.core.MemoriaAparelho
import com.androvr.core.Nucleo
import com.androvr.core.Renderizador
import java.util.Locale

/**
 * Tela provisória da fase 0: desenho OpenGL ES em C++ ocupando a tela inteira e, por cima,
 * um texto com núcleo, tela, Cardboard e quadros por segundo.
 * Segurar o toque na tela (o botão do óculos) por 1 s recentraliza a visão. Na abertura, confere
 * os requisitos mínimos do aparelho e avisa se faltar algo.
 */
class MainActivity : Activity() {
    val renderizador = Renderizador()
    private lateinit var texto: TextView
    private lateinit var resumoInicial: String
    private val atualizador = Handler(Looper.getMainLooper())
    private val toqueLongo = ToqueLongo(1000)
    private var avisoRecentralizadoAteMs = 0L
    private val atualizarTexto = object : Runnable {
        override fun run() {
            val i = renderizador.info()
            val rastreamento = when {
                SystemClock.uptimeMillis() < avisoRecentralizadoAteMs -> "visão recentralizada"
                i.rastreamentoAtivo -> "3DoF"
                else -> "sem rastreamento"
            }
            texto.text = resumoInicial + String.format(
                Locale.ROOT, " | OpenGL ES %d.%d | %s | %.0f qps | pior quadro %.1f ms | %s | %s",
                i.glMaior, i.glMenor, i.modoAtivo.name.lowercase(), i.qps, i.piorQuadroMs, i.placa,
                rastreamento,
            )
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
        }
        // Texto pequeno no alto, para não cobrir o centro da visão de cada olho.
        setContentView(FrameLayout(this).apply {
            addView(superficie)
            addView(texto, FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP or Gravity.CENTER_HORIZONTAL,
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

    companion object {
        /** Como ler os requisitos do aparelho; os testes trocam por um aparelho fictício. */
        @Volatile
        var lerRequisitos: (Activity) -> RequisitosMinimos = { RequisitosMinimos.doAparelho(it) }
    }

    override fun onResume() {
        super.onResume()
        renderizador.retomar()
        atualizador.post(atualizarTexto)
    }

    override fun onPause() {
        atualizador.removeCallbacks(atualizarTexto)
        atualizador.removeCallbacks(verificarToqueLongo)
        toqueLongo.soltar()
        renderizador.pausar()
        super.onPause()
    }

    override fun onWindowFocusChanged(temFoco: Boolean) {
        super.onWindowFocusChanged(temFoco)
        // Depois de um aviso ou de deslizar as barras, volta para a tela cheia.
        if (temFoco) TelaVr.aplicar(this)
    }
}
