package com.androvr

import android.app.Activity
import android.graphics.Color
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.util.Log
import android.view.Gravity
import android.view.SurfaceView
import android.widget.FrameLayout
import android.widget.TextView
import com.androvr.core.Nucleo
import com.androvr.core.Renderizador
import java.util.Locale

/**
 * Tela provisória da fase 0: desenho OpenGL ES em C++ ocupando a tela inteira e, por cima,
 * um texto com núcleo, tela, Cardboard e quadros por segundo.
 */
class MainActivity : Activity() {
    val renderizador = Renderizador()
    private lateinit var texto: TextView
    private lateinit var resumoInicial: String
    private val atualizador = Handler(Looper.getMainLooper())
    private val atualizarTexto = object : Runnable {
        override fun run() {
            val i = renderizador.info()
            texto.text = resumoInicial + String.format(
                Locale.ROOT, " | OpenGL ES %d.%d | %s | %.0f qps | pior quadro %.1f ms | %s",
                i.glMaior, i.glMenor, i.modoAtivo.name.lowercase(), i.qps, i.piorQuadroMs, i.placa,
            )
            atualizador.postDelayed(this, 500)
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        TelaVr.aplicar(this)
        Nucleo.iniciarCardboard(this)
        val tela = TelaVr.tamanhoReal(this)
        val fov = Nucleo.testeCardboard(tela.largura, tela.altura)
        Log.i("AndroVR", "Tela ${tela.largura} x ${tela.altura}; Cardboard FOV olho esquerdo: $fov")
        resumoInicial = "${getString(R.string.app_name)} | núcleo ${Nucleo.versao()} | " +
            "tela ${tela.largura} x ${tela.altura} | Cardboard FOV: $fov"

        val superficie = SurfaceView(this).apply {
            id = R.id.superficie_vr
            holder.addCallback(renderizador)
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
    }

    override fun onResume() {
        super.onResume()
        renderizador.retomar()
        atualizador.post(atualizarTexto)
    }

    override fun onPause() {
        atualizador.removeCallbacks(atualizarTexto)
        renderizador.pausar()
        super.onPause()
    }

    override fun onDestroy() {
        renderizador.encerrar()
        super.onDestroy()
    }

    override fun onWindowFocusChanged(temFoco: Boolean) {
        super.onWindowFocusChanged(temFoco)
        // Depois de um aviso ou de deslizar as barras, volta para a tela cheia.
        if (temFoco) TelaVr.aplicar(this)
    }
}
