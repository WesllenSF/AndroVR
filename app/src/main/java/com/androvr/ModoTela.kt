package com.androvr

import kotlin.math.abs

/** Um modo da tela: resolução e taxa de atualização (Display.Mode, sem Android). */
data class ModoTela(val id: Int, val largura: Int, val altura: Int, val hz: Float) {
    companion object {
        /** Taxa em que o VR roda: 60 Hz em todos os aparelhos (docs/PLANEJAMENTO.md). */
        const val HZ_VR = 60f

        /**
         * Escolhe, entre [modos], o de mesma resolução que [atual] com a taxa mais perto de
         * [hz]. Trocar a resolução da tela não é o objetivo: sem modo assim, fica o [atual].
         */
        fun escolher(modos: List<ModoTela>, atual: ModoTela, hz: Float = HZ_VR): ModoTela =
            modos.filter { it.largura == atual.largura && it.altura == atual.altura }
                .minByOrNull { abs(it.hz - hz) } ?: atual
    }
}
