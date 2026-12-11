package com.androvr

import android.app.Activity
import android.os.Bundle

/** Só para testes (BUG-004): aplica a tela de VR sem nunca chamar setContentView. */
class AtividadeTesteSemConteudo : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        TelaVr.aplicar(this) // de propósito antes de qualquer conteúdo
    }
}
