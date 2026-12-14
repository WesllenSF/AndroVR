package com.androvr

import android.view.KeyEvent
import android.view.MotionEvent
import kotlin.math.abs
import kotlin.math.sqrt

/** Botões de um controle completo (tipo Xbox/PlayStation/genérico Bluetooth). */
enum class BotaoControle {
    A, B, X, Y, L1, R1, L2, R2, ANALOGICO_ESQ, ANALOGICO_DIR, START, SELECT, MODO,
    CIMA, BAIXO, ESQUERDA, DIREITA,
}

/** Posição de um analógico: x para a direita, y para baixo (como o Android), de -1 a 1. */
data class Analogico(val x: Float = 0f, val y: Float = 0f)

/**
 * Estado do joystick (tarefa 1.1.2): botões apertados, analógicos e gatilhos. Puro (sem
 * Android além das constantes de KeyEvent/MotionEvent), para ser testado no PC: quem usa passa
 * o código da tecla e os valores dos eixos.
 *
 * As setas chegam de dois jeitos conforme o controle: como teclas (DPAD_*) ou como o eixo
 * "chapéu" (HAT_X/HAT_Y); os dois viram os mesmos botões. Gatilhos analógicos viram L2/R2
 * apertados a partir da metade.
 */
class EstadoControle(
    /** Raio abaixo do qual o analógico conta como parado (o controle nunca volta ao zero exato). */
    private val zonaMorta: Float = 0.15f,
) {
    private val apertados = mutableSetOf<BotaoControle>()
    private val porTecla = mutableSetOf<BotaoControle>()
    private val porEixo = mutableSetOf<BotaoControle>()

    val pressionados: Set<BotaoControle> get() = apertados.toSet()
    var esquerdo = Analogico(); private set
    var direito = Analogico(); private set
    var gatilhoEsq = 0f; private set
    var gatilhoDir = 0f; private set

    /** Avisado a cada botão que muda (apertou = true / soltou = false). */
    var aoMudarBotao: ((BotaoControle, Boolean) -> Unit)? = null

    fun apertado(b: BotaoControle) = b in apertados

    /**
     * Tecla do controle apertada ou solta. Devolve false se o código não é de um botão do
     * controle (quem chama deixa o Android tratar).
     */
    fun tecla(codigo: Int, apertou: Boolean): Boolean {
        val botao = botaoDaTecla(codigo) ?: return false
        if (apertou) porTecla += botao else porTecla -= botao
        atualizar()
        return true
    }

    /** Novos valores dos eixos; [eixo] devolve o valor de um MotionEvent.AXIS_*. */
    fun eixos(eixo: (Int) -> Float) {
        esquerdo = comZonaMorta(eixo(MotionEvent.AXIS_X), eixo(MotionEvent.AXIS_Y))
        direito = comZonaMorta(eixo(MotionEvent.AXIS_Z), eixo(MotionEvent.AXIS_RZ))
        // Cada controle usa um dos dois eixos para cada gatilho.
        gatilhoEsq = maxOf(eixo(MotionEvent.AXIS_LTRIGGER), eixo(MotionEvent.AXIS_BRAKE)).coerceIn(0f, 1f)
        gatilhoDir = maxOf(eixo(MotionEvent.AXIS_RTRIGGER), eixo(MotionEvent.AXIS_GAS)).coerceIn(0f, 1f)
        val chapeuX = eixo(MotionEvent.AXIS_HAT_X)
        val chapeuY = eixo(MotionEvent.AXIS_HAT_Y)
        porEixo.clear()
        if (chapeuX < -0.5f) porEixo += BotaoControle.ESQUERDA
        if (chapeuX > 0.5f) porEixo += BotaoControle.DIREITA
        if (chapeuY < -0.5f) porEixo += BotaoControle.CIMA
        if (chapeuY > 0.5f) porEixo += BotaoControle.BAIXO
        if (gatilhoEsq >= 0.5f) porEixo += BotaoControle.L2
        if (gatilhoDir >= 0.5f) porEixo += BotaoControle.R2
        atualizar()
    }

    /** Controle desconectado: solta tudo. */
    fun soltarTudo() {
        porTecla.clear()
        porEixo.clear()
        esquerdo = Analogico(); direito = Analogico(); gatilhoEsq = 0f; gatilhoDir = 0f
        atualizar()
    }

    private fun atualizar() {
        val novos = porTecla + porEixo
        val soltos = apertados - novos
        val apertadosAgora = novos - apertados
        apertados.clear()
        apertados += novos
        soltos.forEach { aoMudarBotao?.invoke(it, false) }
        apertadosAgora.forEach { aoMudarBotao?.invoke(it, true) }
    }

    /** Zona morta circular: abaixo do raio é zero; acima, reescala para ir de 0 a 1 sem salto. */
    private fun comZonaMorta(x: Float, y: Float): Analogico {
        val raio = sqrt(x * x + y * y)
        if (raio <= zonaMorta) return Analogico()
        val escala = ((raio - zonaMorta) / (1f - zonaMorta)).coerceAtMost(1f) / raio
        return Analogico(limpar(x * escala), limpar(y * escala))
    }

    private fun limpar(v: Float) = if (abs(v) < 1e-6f) 0f else v

    companion object {
        /** Botão do controle para um código de tecla (KeyEvent.KEYCODE_*), ou null. */
        fun botaoDaTecla(codigo: Int): BotaoControle? = when (codigo) {
            KeyEvent.KEYCODE_BUTTON_A -> BotaoControle.A
            KeyEvent.KEYCODE_BUTTON_B -> BotaoControle.B
            KeyEvent.KEYCODE_BUTTON_X -> BotaoControle.X
            KeyEvent.KEYCODE_BUTTON_Y -> BotaoControle.Y
            KeyEvent.KEYCODE_BUTTON_L1 -> BotaoControle.L1
            KeyEvent.KEYCODE_BUTTON_R1 -> BotaoControle.R1
            KeyEvent.KEYCODE_BUTTON_L2 -> BotaoControle.L2
            KeyEvent.KEYCODE_BUTTON_R2 -> BotaoControle.R2
            KeyEvent.KEYCODE_BUTTON_THUMBL -> BotaoControle.ANALOGICO_ESQ
            KeyEvent.KEYCODE_BUTTON_THUMBR -> BotaoControle.ANALOGICO_DIR
            KeyEvent.KEYCODE_BUTTON_START -> BotaoControle.START
            KeyEvent.KEYCODE_BUTTON_SELECT -> BotaoControle.SELECT
            KeyEvent.KEYCODE_BUTTON_MODE -> BotaoControle.MODO
            KeyEvent.KEYCODE_DPAD_UP -> BotaoControle.CIMA
            KeyEvent.KEYCODE_DPAD_DOWN -> BotaoControle.BAIXO
            KeyEvent.KEYCODE_DPAD_LEFT -> BotaoControle.ESQUERDA
            KeyEvent.KEYCODE_DPAD_RIGHT -> BotaoControle.DIREITA
            // Alguns controles mandam o centro das setas no lugar do A.
            KeyEvent.KEYCODE_DPAD_CENTER -> BotaoControle.A
            else -> null
        }
    }
}
