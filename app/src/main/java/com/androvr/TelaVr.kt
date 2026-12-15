package com.androvr

import android.app.Activity
import android.graphics.Point
import android.os.Build
import android.view.Display
import android.view.View
import android.view.WindowInsets
import android.view.WindowInsetsController
import android.view.WindowManager
import com.androvr.core.TamanhoTela

/**
 * Prepara a janela de uma Activity para o VR (tarefa 0.4.1): tela cheia imersiva (sem barras
 * do sistema, usando também a área do recorte da câmera), tela sempre ligada, e taxa de
 * atualização travada em 60 Hz (tarefa 0.5.1: telas de 90/120 Hz também rodam a 60).
 * A orientação paisagem fixa fica no AndroidManifest.
 */
object TelaVr {
    fun aplicar(atividade: Activity) {
        val janela = atividade.window
        janela.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        val modo = modoVr(atividade)
        if (janela.attributes.preferredDisplayModeId != modo.id) {
            janela.attributes = janela.attributes.apply { preferredDisplayModeId = modo.id }
        }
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

    private fun tela(atividade: Activity): Display =
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) atividade.display!!
        else @Suppress("DEPRECATION") atividade.windowManager.defaultDisplay

    private fun Display.Mode.paraModoTela() =
        ModoTela(modeId, physicalWidth, physicalHeight, refreshRate)

    /** Modo de tela do VR: mesma resolução, taxa mais perto de 60 Hz. */
    fun modoVr(atividade: Activity): ModoTela {
        val tela = tela(atividade)
        return ModoTela.escolher(tela.supportedModes.map { it.paraModoTela() }, tela.mode.paraModoTela())
    }

    /** Taxa de atualização em uso agora, em Hz. */
    fun hzAtual(atividade: Activity): Float = tela(atividade).refreshRate

    /** Tamanho físico da tela inteira (com a área das barras e do recorte), em paisagem. */
    /** Densidade física da tela, em pixels por mm (média dos dois eixos). */
    fun pixelsPorMm(atividade: Activity): Float {
        val m = atividade.resources.displayMetrics
        return (m.xdpi + m.ydpi) / 2 / 25.4f
    }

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
