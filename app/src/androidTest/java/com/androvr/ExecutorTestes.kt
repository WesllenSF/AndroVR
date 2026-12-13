package com.androvr

import androidx.test.runner.AndroidJUnitRunner

/**
 * Executor dos testes instrumentados do app.
 *
 * BUG-007: no MIUI, a permissão "Exibir janelas pop-up ao executar em segundo plano"
 * (MIUIOP 10021) volta a ser negada a cada instalação, e sem ela o MIUI descarta a abertura da
 * tela pelos testes. Ela é liberada aqui, com permissão de shell, antes do primeiro teste.
 * Fora do MIUI a operação 10021 não existe e o comando não tem efeito.
 */
class ExecutorTestes : AndroidJUnitRunner() {
    override fun onStart() {
        comandoShell("appops set ${targetContext.packageName} 10021 allow")
        super.onStart()
    }
}
