package com.androvr.core

import android.graphics.Bitmap
import android.graphics.BitmapFactory
import androidx.test.platform.app.InstrumentationRegistry
import java.io.File
import java.nio.ByteBuffer

/**
 * Testes de imagem de referência no celular: compara com os PNGs de core/src/test/referencias
 * (empacotados como assets do teste). Em caso de falha grava a imagem obtida no celular, em
 * /sdcard/Android/data/com.androvr.core.test/files/referencias-falhas/ (pegar com adb pull).
 */
object ReferenciaImagem {
    class Resultado(val ok: Boolean, val mensagem: String)

    fun confere(nome: String, obtida: ByteArray, largura: Int, altura: Int, toleranciaCanal: Int = 0): Resultado {
        val instrumentacao = InstrumentationRegistry.getInstrumentation()
        val opcoes = BitmapFactory.Options().apply {
            inPremultiplied = false
            inPreferredConfig = Bitmap.Config.ARGB_8888
        }
        val bitmap = instrumentacao.context.assets.open("$nome.png").use {
            BitmapFactory.decodeStream(it, null, opcoes)
        } ?: return Resultado(false, "não consegui ler a referência $nome.png")

        if (bitmap.width != largura || bitmap.height != altura) {
            gravarFalha(nome, obtida, largura, altura)
            return Resultado(false, "$nome: tamanho esperado ${bitmap.width}x${bitmap.height}, obtido ${largura}x$altura")
        }
        // ARGB_8888 guarda os bytes na ordem R, G, B, A — o mesmo formato do núcleo C++.
        val esperada = ByteBuffer.allocate(largura * altura * 4).also { bitmap.copyPixelsToBuffer(it) }.array()
        val (diferentes, maior) = Nucleo.compararImagens(esperada, obtida, largura, altura, toleranciaCanal)
            ?: return Resultado(false, "$nome: tamanho dos dados não bate")
        if (diferentes == 0) return Resultado(true, "ok")
        val arquivo = gravarFalha(nome, obtida, largura, altura)
        return Resultado(false, "$nome: $diferentes pixels diferentes (maior diferença $maior). Obtida: $arquivo")
    }

    private fun gravarFalha(nome: String, obtida: ByteArray, largura: Int, altura: Int): String {
        val contexto = InstrumentationRegistry.getInstrumentation().context
        val pasta = File(contexto.getExternalFilesDir(null), "referencias-falhas").apply { mkdirs() }
        val arquivo = File(pasta, "$nome.obtida.png")
        val bitmap = Bitmap.createBitmap(largura, altura, Bitmap.Config.ARGB_8888)
        bitmap.copyPixelsFromBuffer(ByteBuffer.wrap(obtida))
        arquivo.outputStream().use { bitmap.compress(Bitmap.CompressFormat.PNG, 100, it) }
        return arquivo.absolutePath
    }
}
