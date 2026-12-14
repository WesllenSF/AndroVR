package com.androvr

/** O que o joystick faz no AndroVR (tarefa 1.1.3). */
enum class AcaoControle(
    val nome: String,
    /** true: segurar o botão 1 s; false: apertar. Fixo por ação; o botão é que se escolhe. */
    val segurar: Boolean,
) {
    SELECIONAR("Selecionar", false),
    VOLTAR("Voltar", false),
    MENU("Menu", false),
    RECENTRALIZAR("Recentralizar (segurar 1 s)", true),
}

/** Como os botões aparecem escritos: controle da Sony (padrão) ou da Microsoft. */
enum class EstiloControle { PLAYSTATION, XBOX }

/**
 * Qual botão faz cada ação (tarefa 1.1.3). Puro, testado no PC. Padrão (decisão do usuário,
 * 2026-12-14, nomes do PlayStation): ✕ seleciona, ◯ volta, Options abre o menu e segurar
 * Options 1 s recentraliza.
 */
class MapeamentoControle(botoes: Map<AcaoControle, BotaoControle> = PADRAO) {
    private val botoes = PADRAO.toMutableMap().apply { putAll(botoes) }

    fun botao(acao: AcaoControle): BotaoControle = botoes.getValue(acao)

    /** Ações de apertar e de segurar ligadas a [botao]. */
    fun acaoAoApertar(botao: BotaoControle) = botoes.entries.firstOrNull { it.value == botao && !it.key.segurar }?.key
    fun acaoAoSegurar(botao: BotaoControle) = botoes.entries.firstOrNull { it.value == botao && it.key.segurar }?.key

    /**
     * Liga [acao] a [botao]. Se outra ação do mesmo tipo (apertar/segurar) já usava esse botão,
     * as duas trocam de botão, para nenhuma ficar sem e nenhum botão fazer duas coisas.
     */
    fun atribuir(acao: AcaoControle, botao: BotaoControle) {
        val anterior = botoes.getValue(acao)
        val outra = botoes.entries.firstOrNull { it.key != acao && it.value == botao && it.key.segurar == acao.segurar }?.key
        botoes[acao] = botao
        if (outra != null) botoes[outra] = anterior
    }

    /** Texto para guardar nas configurações: "SELECIONAR=A;VOLTAR=B;...". */
    fun paraTexto(): String = AcaoControle.entries.joinToString(";") { "${it.name}=${botoes.getValue(it).name}" }

    override fun equals(other: Any?) = other is MapeamentoControle && other.botoes == botoes
    override fun hashCode() = botoes.hashCode()

    companion object {
        val PADRAO: Map<AcaoControle, BotaoControle> = mapOf(
            AcaoControle.SELECIONAR to BotaoControle.A,
            AcaoControle.VOLTAR to BotaoControle.B,
            AcaoControle.MENU to BotaoControle.START,
            AcaoControle.RECENTRALIZAR to BotaoControle.START,
        )

        /** Lê o texto de [paraTexto]; o que estiver ilegível ou faltando fica no padrão. */
        fun deTexto(texto: String?): MapeamentoControle {
            val m = MapeamentoControle()
            texto?.split(';')?.forEach { par ->
                val (acao, botao) = par.split('=').takeIf { it.size == 2 } ?: return@forEach
                val a = AcaoControle.entries.firstOrNull { it.name == acao } ?: return@forEach
                val b = BotaoControle.entries.firstOrNull { it.name == botao } ?: return@forEach
                m.atribuir(a, b)
            }
            return m
        }

        /** Nome do botão como aparece no controle. */
        fun nome(botao: BotaoControle, estilo: EstiloControle): String {
            val ps = estilo == EstiloControle.PLAYSTATION
            return when (botao) {
                BotaoControle.A -> if (ps) "✕" else "A"
                BotaoControle.B -> if (ps) "◯" else "B"
                BotaoControle.X -> if (ps) "□" else "X"
                BotaoControle.Y -> if (ps) "△" else "Y"
                BotaoControle.L1 -> if (ps) "L1" else "LB"
                BotaoControle.R1 -> if (ps) "R1" else "RB"
                BotaoControle.L2 -> if (ps) "L2" else "LT"
                BotaoControle.R2 -> if (ps) "R2" else "RT"
                BotaoControle.ANALOGICO_ESQ -> if (ps) "L3" else "LS"
                BotaoControle.ANALOGICO_DIR -> if (ps) "R3" else "RS"
                BotaoControle.START -> if (ps) "Options" else "Menu"
                BotaoControle.SELECT -> if (ps) "Share" else "View"
                BotaoControle.MODO -> if (ps) "PS" else "Xbox"
                BotaoControle.CIMA -> "↑"
                BotaoControle.BAIXO -> "↓"
                BotaoControle.ESQUERDA -> "←"
                BotaoControle.DIREITA -> "→"
            }
        }
    }
}

/**
 * Transforma botões apertados e soltos em ações (tarefa 1.1.3). Puro: quem usa informa os
 * instantes. Um botão só de apertar dispara na hora. Um botão que também tem ação de segurar
 * (Options, no padrão) espera: soltou antes de [duracaoSegurarMs] → ação de apertar; segurou
 * até lá → ação de segurar, e soltar depois não faz mais nada.
 */
class InterpretadorControle(
    var mapeamento: MapeamentoControle,
    val duracaoSegurarMs: Long = 1000,
) {
    private val apertadoEm = mutableMapOf<BotaoControle, Long>()
    private val jaSegurou = mutableSetOf<BotaoControle>()

    fun botao(botao: BotaoControle, apertou: Boolean, agoraMs: Long): List<AcaoControle> {
        val apertar = mapeamento.acaoAoApertar(botao)
        val segurar = mapeamento.acaoAoSegurar(botao)
        if (apertou) {
            apertadoEm[botao] = agoraMs
            jaSegurou -= botao
            return if (apertar != null && segurar == null) listOf(apertar) else emptyList()
        }
        val inicio = apertadoEm.remove(botao) ?: return emptyList()
        val segurou = botao in jaSegurou
        jaSegurou -= botao
        return if (segurar != null && apertar != null && !segurou && agoraMs - inicio < duracaoSegurarMs) {
            listOf(apertar)
        } else {
            emptyList()
        }
    }

    /** Ações de segurar que completaram o tempo até [agoraMs] (cada uma uma vez por aperto). */
    fun verificar(agoraMs: Long): List<AcaoControle> = apertadoEm.mapNotNull { (botao, inicio) ->
        val segurar = mapeamento.acaoAoSegurar(botao)
        if (segurar != null && botao !in jaSegurou && agoraMs - inicio >= duracaoSegurarMs) {
            jaSegurou += botao
            segurar
        } else {
            null
        }
    }

    /** Quando chamar [verificar] de novo (null: nenhum botão de segurar apertado). */
    fun proximaVerificacaoMs(): Long? = apertadoEm.filter { (b, _) ->
        mapeamento.acaoAoSegurar(b) != null && b !in jaSegurou
    }.values.minOrNull()?.plus(duracaoSegurarMs)

    /** Controle desligado ou app em segundo plano: esquece os botões apertados. */
    fun soltarTudo() {
        apertadoEm.clear()
        jaSegurou.clear()
    }
}
