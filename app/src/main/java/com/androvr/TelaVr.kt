package com.androvr

import android.app.Activity
import android.graphics.Point
import android.os.Build
import android.view.View
import android.view.WindowInsets
import android.view.WindowInsetsController
import android.view.WindowManager
import com.androvr.core.TamanhoTela

/**
 * Prepara a janela de uma Activity para o VR (tarefa 0.4.1): tela cheia imersiva (sem barras
 * do sistema, usando também a área do recorte da câmera), tela sempre ligada.
 * A orientação paisagem fixa fica no AndroidManifest.
 */
object TelaVr {
    fun aplicar(atividade: Activity) {
        val janela = atividade.window
        janela.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            janela.attributes = janela.attributes.apply {
                layoutInDisplayCutoutMode =
                    WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES
            }
        }
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            janela.setDecorFitsSystemWindows(false)
            // decorView cria a janela se ainda não existir; window.insetsController sem ela
            // fecha o app no Android 13 quando chamado antes do setContentView (BUG-004).
            janela.decorView.windowInsetsController?.let {
                it.hide(WindowInsets.Type.systemBars())
                it.systemBarsBehavior = WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            }
        } else {
            @Suppress("DEPRECATION")
            janela.decorView.systemUiVisibility = (View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                or View.SYSTEM_UI_FLAG_FULLSCREEN
                or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                or View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                or View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                or View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN)
        }
    }

    /** Tamanho físico da tela inteira (com a área das barras e do recorte), em paisagem. */
    fun tamanhoReal(atividade: Activity): TamanhoTela {
        val tamanho = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            val limites = atividade.windowManager.maximumWindowMetrics.bounds
            TamanhoTela(limites.width(), limites.height())
        } else {
            val ponto = Point()
            @Suppress("DEPRECATION")
            atividade.windowManager.defaultDisplay.getRealSize(ponto)
            TamanhoTela(ponto.x, ponto.y)
        }
        return tamanho.emPaisagem()
    }
}
