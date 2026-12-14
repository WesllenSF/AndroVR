package com.androvr

/**
 * Reconhece um toque segurado por [duracaoMs] (o botão do óculos Cardboard encosta na tela).
 * Classe pura, sem Android, para ser testada no PC: quem usa informa os instantes.
 *
 * Dispara uma vez só por toque: depois de reconhecido, só vale de novo após soltar.
 */
class ToqueLongo(val duracaoMs: Long = 1000) {
    private var inicioMs: Long? = null
    private var disparou = false

    /** Dedo (ou botão do óculos) encostou na tela. */
    fun pressionar(agoraMs: Long) {
        inicioMs = agoraMs
        disparou = false
    }

    /** Soltou, ou o sistema cancelou o toque. */
    fun soltar() {
        inicioMs = null
    }

    /** Verdadeiro uma única vez, quando o toque atual completa [duracaoMs]. */
    fun verificar(agoraMs: Long): Boolean {
        val inicio = inicioMs ?: return false
        if (disparou || agoraMs - inicio < duracaoMs) return false
        disparou = true
        return true
    }
}
