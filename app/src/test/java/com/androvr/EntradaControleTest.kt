package com.androvr

import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/** BUG-011: só fontes de joystick contam como controle. Valores das constantes do Android. */
class EntradaControleTest {
    private val gamepad = 0x00000401
    private val joystick = 0x01000010
    private val teclado = 0x00000101
    private val dpad = 0x00000201
    private val toque = 0x00001002

    @Test
    fun tecladoDoSistemaNaoEhControle() {
        assertFalse(EntradaControle.fontesDeControle(teclado))  // de onde vem o gesto de voltar
        assertFalse(EntradaControle.fontesDeControle(dpad))
        assertFalse(EntradaControle.fontesDeControle(toque))
        assertFalse(EntradaControle.fontesDeControle(teclado or toque))
        assertFalse(EntradaControle.fontesDeControle(0))
    }

    @Test
    fun gamepadEJoystickSaoControle() {
        assertTrue(EntradaControle.fontesDeControle(gamepad))
        assertTrue(EntradaControle.fontesDeControle(joystick))
        assertTrue(EntradaControle.fontesDeControle(gamepad or joystick or teclado))
    }
}
