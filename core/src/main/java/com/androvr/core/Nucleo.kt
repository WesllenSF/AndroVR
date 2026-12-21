package com.androvr.core

import android.app.Activity

/** Acesso ao núcleo nativo em C++ (libandrovr.so). */
object Nucleo {
    init {
        System.loadLibrary("androvr")
    }

    /** Versão do núcleo C++; serve para conferir que a ponte JNI funciona. */
    external fun versao(): String

    /**
     * Inicializa o Cardboard SDK. Chamar antes de qualquer outra função dele.
     * Precisa ser uma Activity: o SDK lê a tela pelo contexto, e contextos sem tela
     * (como o applicationContext) fazem o app fechar no Android 11+ (BUG-001).
     */
    external fun iniciarCardboard(atividade: Activity)

    /**
     * Teste de integração do Cardboard: campo de visão (graus) do olho esquerdo de um
     * óculos Cardboard V1 numa tela de [largura] x [altura] pixels: "esq,dir,baixo,cima".
     */
    external fun testeCardboard(largura: Int, altura: Int): String

    /** Grade de calibração com cruz central, em bytes RGBA (linhas de cima para baixo). */
    external fun gerarGradeCalibracao(largura: Int, altura: Int): ByteArray

    /**
     * Padrão de alinhamento de um olho (0 = esquerdo, 1 = direito), em bytes RGBA de cima para
     * baixo: grade e círculo iguais nos dois olhos, cruz e tracinhos na cor de cada olho.
     */
    external fun gerarPadraoAlinhamento(largura: Int, altura: Int, olho: Int): ByteArray

    /**
     * Compara duas imagens RGBA do mesmo tamanho. Retorna [pixelsDiferentes, maiorDiferenca],
     * ou null se os tamanhos não baterem. Usado nos testes de imagem de referência.
     */
    external fun compararImagens(
        esperada: ByteArray, obtida: ByteArray, largura: Int, altura: Int, toleranciaCanal: Int,
    ): IntArray?

    /**
     * Compositor por software (tarefa 1.2.4): leva a imagem dos olhos lado a lado ([olhos], RGBA de
     * cima para baixo) para uma tela de [larguraTela] x [alturaTela] do mesmo jeito que a GPU, com
     * o perfil em texto "androvr-perfil 1". Serve de referência para conferir o que a GPU desenhou.
     * null se o perfil não for válido ou os tamanhos não baterem.
     */
    external fun comporTela(
        olhos: ByteArray, larguraOlhos: Int, alturaOlhos: Int, perfil: String,
        larguraTela: Int, alturaTela: Int, pixelsPorMm: Float, curvatura: Boolean,
    ): ByteArray?
}
