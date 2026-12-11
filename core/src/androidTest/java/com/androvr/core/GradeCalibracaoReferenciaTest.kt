package com.androvr.core

import androidx.test.ext.junit.runners.AndroidJUnit4
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

/** A grade gerada no celular (ARM) tem que ser idêntica à referência aprovada no PC. */
@RunWith(AndroidJUnit4::class)
class GradeCalibracaoReferenciaTest {
    private fun confere(nome: String, largura: Int, altura: Int) {
        val r = ReferenciaImagem.confere(nome, Nucleo.gerarGradeCalibracao(largura, altura), largura, altura)
        assertTrue(r.mensagem, r.ok)
    }

    @Test
    fun grade640x360() = confere("grade_calibracao_640x360", 640, 360)

    @Test
    fun gradeOlhoRedmiNote8() = confere("grade_calibracao_1170x1080", 1170, 1080)
}
