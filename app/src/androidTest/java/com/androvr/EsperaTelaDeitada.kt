package com.androvr

import com.androvr.core.Renderizador
import org.junit.Assert.assertTrue

/**
 * A tela VR abre a partir da tela inicial em pé e gira para deitada: por um instante a
 * superfície tem o tamanho da tela em pé. Testes que capturam imagem ou leem a orientação
 * esperam a superfície deitada e alguns quadros desenhados nela (máximo 5 s).
 */
fun esperarTelaDeitada(r: Renderizador, limiteMs: Long = 5000) {
    val fim = System.currentTimeMillis() + limiteMs
    var info = r.info()
    while (info.largura <= info.altura && System.currentTimeMillis() < fim) {
        Thread.sleep(50)
        info = r.info()
    }
    assertTrue("superfície não ficou deitada: ${info.largura}x${info.altura}", info.largura > info.altura)
    val inicio = info.quadros
    while (r.info().quadros < inicio + 3 && System.currentTimeMillis() < fim) Thread.sleep(20)
}
