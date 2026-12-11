package com.androvr

import android.app.Activity
import android.os.Bundle
import android.util.Log
import android.view.Gravity
import android.widget.TextView
import com.androvr.core.Nucleo
import com.androvr.core.TamanhoTela

/** Tela inicial provisória (fase 0): só confirma que o app compila e abre. */
class MainActivity : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        Nucleo.iniciarCardboard(this)
        val metricas = resources.displayMetrics
        val tela = TamanhoTela(metricas.widthPixels, metricas.heightPixels).emPaisagem()
        val fov = Nucleo.testeCardboard(tela.largura, tela.altura)
        Log.i("AndroVR", "Cardboard FOV olho esquerdo (${tela.largura} x ${tela.altura}): $fov")
        setContentView(TextView(this).apply {
            text = "${getString(R.string.app_name)}\nnúcleo ${Nucleo.versao()}\nCardboard FOV: $fov"
            textSize = 32f
            gravity = Gravity.CENTER
        })
    }
}
