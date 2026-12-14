package com.androvr

import android.view.InputDevice
import android.view.InputEvent

/** Diz se um evento veio de um joystick (e não das teclas do próprio celular). */
object EntradaControle {
    /**
     * As fontes só contam como controle com **todos** os bits do GAMEPAD ou do JOYSTICK: o
     * teclado do sistema (0x101) tem em comum com o GAMEPAD (0x401) o bit de "botão" (BUG-011).
     */
    fun fontesDeControle(fontes: Int): Boolean =
        fontes and InputDevice.SOURCE_GAMEPAD == InputDevice.SOURCE_GAMEPAD ||
            fontes and InputDevice.SOURCE_JOYSTICK == InputDevice.SOURCE_JOYSTICK

    fun ehDoControle(evento: InputEvent): Boolean =
        fontesDeControle(evento.source) || fontesDeControle(evento.device?.sources ?: 0)
}
