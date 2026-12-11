package com.androvr

import android.app.Activity
import android.os.Bundle
import android.util.Log
import android.view.Gravity
import android.widget.TextView
import com.androvr.core.Nucleo

/** Tela inicial provisória (fase 0): confirma núcleo, Cardboard e tela cheia em paisagem. */
class MainActivity : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        TelaVr.aplicar(this)
        Nucleo.iniciarCardboard(this)
        val tela = TelaVr.tamanhoReal(this)
        val fov = Nucleo.testeCardboard(tela.largura, tela.altura)
        Log.i("AndroVR", "Tela ${tela.largura} x ${tela.altura}; Cardboard FOV olho esquerdo: $fov")
        setContentView(TextView(this).apply {
            text = "${getString(R.string.app_name)}\nnúcleo ${Nucleo.versao()}\n" +
                "tela ${tela.largura} x ${tela.altura}\nCardboard FOV: $fov"
            textSize = 32f
            gravity = Gravity.CENTER
        })
    }

    override fun onWindowFocusChanged(temFoco: Boolean) {
        super.onWindowFocusChanged(temFoco)
        // Depois de um aviso ou de deslizar as barras, volta para a tela cheia.
        if (temFoco) TelaVr.aplicar(this)
    }
}
