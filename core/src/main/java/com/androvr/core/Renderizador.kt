package com.androvr.core

import android.view.Surface
import android.view.SurfaceHolder

/** Como os dois olhos são desenhados (mesmos valores de androvr::ModoEstereo no C++). */
enum class ModoEstereo(val codigo: Int) {
    /** Multiview se o aparelho suportar, senão sequencial (padrão). */
    AUTOMATICO(0),
    /** Um olho de cada vez; funciona em qualquer aparelho. */
    SEQUENCIAL(1),
    /** Os dois olhos numa passada só (GL_OVR_multiview); sem suporte, cai no sequencial. */
    MULTIVIEW(2);

    companion object {
        fun doCodigo(codigo: Int) = entries.first { it.codigo == codigo }
    }
}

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
    /** Modo em uso de fato (nunca AUTOMATICO). */
    val modoAtivo: ModoEstereo,
    val multiviewDisponivel: Boolean,
    /** A pose do último quadro veio do rastreador da cabeça (falso: cabeça parada). */
    val rastreamentoAtivo: Boolean,
    /** Orientação da cabeça no último quadro: quatérnio [x, y, z, w] (mundo → cabeça). */
    val orientacao: DoubleArray,
    /** Quantas vezes a visão foi recentralizada desde que o app abriu. */
    val recentralizacoes: Long,
    /** O aparelho informa quando cada quadro aparece na tela (atraso medido). */
    val atrasoMedido: Boolean,
    /** Mediana recente do atraso pose → tela, em ms; null enquanto não há amostras. */
    val atrasoRecenteMs: Double?,
    /** Quanto à frente a pose da cabeça está sendo prevista, em ms. */
    val previsaoMs: Double,
    /**
     * Quando o primeiro quadro da cena foi entregue à tela neste processo, no relógio do
     * SystemClock.uptimeMillis; null enquanto nenhum.
     */
    val primeiroQuadroMs: Long?,
    /**
     * Mediana recente do atraso entre ler a pose e o compositor do Android pegar o quadro, em ms:
     * a parte do atraso que o app controla (o resto até a tela é do compositor). null: sem medida.
     */
    val capturaRecenteMs: Double?,
    /** A correção da curvatura da lente está sendo aplicada (tarefa 1.2.2). */
    val correcaoLenteAtiva: Boolean,
)

/** Resultado de uma medição longa dos quadros (tarefa 0.5.1). Tempos em milissegundos. */
data class MedicaoQuadros(
    /** Intervalos medidos (quadros desenhados menos um). */
    val quadros: Long,
    val segundos: Double,
    val qpsMedio: Double,
    /** Intervalo típico entre quadros. */
    val medianaMs: Double,
    /** 99% dos intervalos ficam abaixo disto. */
    val p99Ms: Double,
    val piorMs: Double,
    /** Intervalos acima de 1,5 período da tela: o quadro perdeu a vez e a imagem repetiu. */
    val atrasados: Long,
    /** Atraso entre ler a pose da cabeça e o quadro aparecer na tela (tarefa 0.5.2). */
    val atraso: AtrasoPoseTela?,
) {
    val porcentoAtrasados: Double get() = if (quadros > 0) atrasados * 100.0 / quadros else 0.0
}

/**
 * Atraso entre ler a pose da cabeça e o quadro desenhado com ela aparecer na tela, em ms.
 * Não inclui o caminho do sensor até o app nem o tempo dos pixels mudarem de cor.
 */
data class AtrasoPoseTela(
    val amostras: Long,
    val mediaMs: Double,
    val medianaMs: Double,
    val p99Ms: Double,
    val piorMs: Double,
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

    /** A direção para onde a cabeça olha agora vira a frente. */
    fun recentralizar() = nativoRecentralizar()

    /**
     * Liga ou desliga o rastreamento da cabeça (padrão: ligado). Desligado, a cabeça fica parada
     * olhando para a frente; usado nos testes que medem a imagem.
     */
    fun definirRastreamento(ligado: Boolean) = nativoDefinirRastreamento(ligado)

    /** Começa uma medição longa dos quadros numa tela de [hzTela] (atraso = 1,5 período). */
    fun iniciarMedicao(hzTela: Double) = nativoIniciarMedicao(hzTela)

    /** Termina a medição começada em [iniciarMedicao] e devolve o resultado. */
    fun terminarMedicao(): MedicaoQuadros {
        val n = nativoTerminarMedicao()
        return MedicaoQuadros(
            quadros = n[0].toLong(), segundos = n[1], qpsMedio = n[2], medianaMs = n[3],
            p99Ms = n[4], piorMs = n[5], atrasados = n[6].toLong(),
            atraso = if (n[7] != 0.0 && n[8] > 0) {
                AtrasoPoseTela(n[8].toLong(), n[9], n[10], n[11], n[12])
            } else {
                null
            },
        )
    }

    /** Escolhe como desenhar os dois olhos; vale a partir do próximo quadro. */
    fun definirModoEstereo(modo: ModoEstereo) = nativoDefinirModoEstereo(modo.codigo)

    /**
     * Liga/desliga a correção da curvatura da lente (tarefa 1.2.2); [pixelsPorMm] é a densidade
     * física da tela. Vale a partir do próximo quadro.
     */
    fun definirCorrecaoLente(ligada: Boolean, pixelsPorMm: Float) = nativoDefinirCorrecaoLente(ligada, pixelsPorMm)

    /**
     * Perfil de calibração (tarefa 1.2.3), no texto "androvr-perfil 1" do núcleo; vale a partir
     * do próximo quadro. false se o texto não for de um perfil (aí nada muda).
     */
    fun definirPerfil(texto: String): Boolean = nativoDefinirPerfil(texto)

    /**
     * Mostra o padrão de alinhamento dos olhos (grade, círculo, cruz e tracinhos na cor de cada
     * olho; ver [Nucleo.gerarPadraoAlinhamento]) no lugar da cena 3D (padrão: desligado). Vale a
     * partir do próximo quadro.
     */
    fun definirGrade(ligada: Boolean) = nativoDefinirGrade(ligada)

    /** Imagem dos dois olhos do próximo quadro; null se não chegar em [limiteMs]. */
    fun capturarOlhos(limiteMs: Int = 2000): ImagemOlhos? = capturar(limiteMs, false)

    /** A tela inteira do próximo quadro, como aparece (com lente, deslocamento e máscara). */
    fun capturarTela(limiteMs: Int = 2000): ImagemOlhos? = capturar(limiteMs, true)

    private fun capturar(limiteMs: Int, tela: Boolean): ImagemOlhos? {
        val r = nativoCapturarOlhos(limiteMs, tela) ?: return null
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
            modoAtivo = ModoEstereo.doCodigo(n[7].toInt()),
            multiviewDisponivel = n[8] != 0.0,
            rastreamentoAtivo = n[9] != 0.0,
            orientacao = n.copyOfRange(10, 14),
            recentralizacoes = n[14].toLong(),
            atrasoMedido = n[15] != 0.0,
            atrasoRecenteMs = n[16].takeIf { it >= 0 },
            previsaoMs = n[17],
            primeiroQuadroMs = n[18].toLong().takeIf { it > 0 },
            capturaRecenteMs = n[19].takeIf { it >= 0 },
            correcaoLenteAtiva = n[20] != 0.0,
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
        @JvmStatic external fun nativoCapturarOlhos(limiteMs: Int, tela: Boolean): Array<Any>?
        @JvmStatic external fun nativoDefinirModoEstereo(modo: Int)
        @JvmStatic external fun nativoDefinirCorrecaoLente(ligada: Boolean, pixelsPorMm: Float)
        @JvmStatic external fun nativoDefinirPerfil(texto: String): Boolean
        @JvmStatic external fun nativoDefinirGrade(ligada: Boolean)
        @JvmStatic external fun nativoRecentralizar()
        @JvmStatic external fun nativoDefinirRastreamento(ligado: Boolean)
        @JvmStatic external fun nativoIniciarMedicao(hzTela: Double)
        @JvmStatic external fun nativoTerminarMedicao(): DoubleArray
    }
}
