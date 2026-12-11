package com.androvr.core

import android.view.Surface
import android.view.SurfaceHolder

/** Informações do renderizador nativo, para o painel de diagnóstico e os testes. */
data class InfoRenderizador(
    val versaoGl: String,
    val placa: String,
    val glMaior: Int,
    val glMenor: Int,
    val qps: Double,
    val piorQuadroMs: Double,
    val quadros: Long,
    val largura: Int,
    val altura: Int,
)

/** Imagem RGBA (de cima para baixo) dos dois olhos lado a lado. */
class ImagemOlhos(val largura: Int, val altura: Int, val rgba: ByteArray) {
    /** Cor do pixel em (x, y): [r, g, b] de 0 a 255. */
    fun cor(x: Int, y: Int): IntArray {
        val i = (y * largura + x) * 4
        return intArrayOf(rgba[i].toInt() and 0xFF, rgba[i + 1].toInt() and 0xFF, rgba[i + 2].toInt() and 0xFF)
    }
}

/**
 * Liga uma SurfaceView ao laço de renderização em C++ (OpenGL ES 3.0 numa linha de execução
 * própria). Registrar com `surfaceView.holder.addCallback(renderizador)` e repassar o ciclo de
 * vida da tela: [retomar] no onResume, [pausar] no onPause e [encerrar] no onDestroy.
 */
class Renderizador : SurfaceHolder.Callback {
    init {
        Nucleo.versao() // garante que a libandrovr.so foi carregada
    }

    override fun surfaceCreated(holder: SurfaceHolder) = nativoSuperficieCriada(holder.surface)
    override fun surfaceChanged(holder: SurfaceHolder, formato: Int, largura: Int, altura: Int) {}
    override fun surfaceDestroyed(holder: SurfaceHolder) = nativoSuperficieDestruida()

    fun retomar() = nativoRetomar()
    fun pausar() = nativoPausar()
    fun encerrar() = nativoEncerrar()

    /** Imagem dos dois olhos do próximo quadro; null se não chegar em [limiteMs]. */
    fun capturarOlhos(limiteMs: Int = 2000): ImagemOlhos? {
        val r = nativoCapturarOlhos(limiteMs) ?: return null
        val tamanho = r[1] as IntArray
        return ImagemOlhos(tamanho[0], tamanho[1], r[0] as ByteArray)
    }

    fun info(): InfoRenderizador {
        val texto = nativoInfoTexto()
        val n = nativoInfoNumeros()
        return InfoRenderizador(
            versaoGl = texto[0], placa = texto[1],
            glMaior = n[0].toInt(), glMenor = n[1].toInt(),
            qps = n[2], piorQuadroMs = n[3], quadros = n[4].toLong(),
            largura = n[5].toInt(), altura = n[6].toInt(),
        )
    }

    private companion object {
        @JvmStatic external fun nativoSuperficieCriada(superficie: Surface)
        @JvmStatic external fun nativoSuperficieDestruida()
        @JvmStatic external fun nativoPausar()
        @JvmStatic external fun nativoRetomar()
        @JvmStatic external fun nativoEncerrar()
        @JvmStatic external fun nativoInfoTexto(): Array<String>
        @JvmStatic external fun nativoInfoNumeros(): DoubleArray
        @JvmStatic external fun nativoCapturarOlhos(limiteMs: Int): Array<Any>?
    }
}
