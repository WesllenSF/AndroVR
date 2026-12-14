package com.androvr

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class MapeamentoControleTest {
    @Test
    fun padraoDoUsuario() {
        val m = MapeamentoControle()
        assertEquals(BotaoControle.A, m.botao(AcaoControle.SELECIONAR))       // ✕
        assertEquals(BotaoControle.B, m.botao(AcaoControle.VOLTAR))           // ◯
        assertEquals(BotaoControle.START, m.botao(AcaoControle.MENU))         // Options
        assertEquals(BotaoControle.START, m.botao(AcaoControle.RECENTRALIZAR)) // segurar Options
    }

    @Test
    fun acoesDeApertarEDeSegurarNoMesmoBotao() {
        val m = MapeamentoControle()
        assertEquals(AcaoControle.MENU, m.acaoAoApertar(BotaoControle.START))
        assertEquals(AcaoControle.RECENTRALIZAR, m.acaoAoSegurar(BotaoControle.START))
        assertNull(m.acaoAoSegurar(BotaoControle.A))
        assertNull(m.acaoAoApertar(BotaoControle.Y))
    }

    @Test
    fun atribuirBotaoLivre() {
        val m = MapeamentoControle()
        m.atribuir(AcaoControle.SELECIONAR, BotaoControle.Y)
        assertEquals(BotaoControle.Y, m.botao(AcaoControle.SELECIONAR))
        assertNull(m.acaoAoApertar(BotaoControle.A))
    }

    @Test
    fun atribuirBotaoOcupadoTrocaAsDuasAcoes() {
        val m = MapeamentoControle()
        m.atribuir(AcaoControle.SELECIONAR, BotaoControle.B)  // ◯ era do voltar
        assertEquals(BotaoControle.B, m.botao(AcaoControle.SELECIONAR))
        assertEquals(BotaoControle.A, m.botao(AcaoControle.VOLTAR))
    }

    @Test
    fun segurarPodeDividirBotaoComApertar() {
        val m = MapeamentoControle()
        m.atribuir(AcaoControle.RECENTRALIZAR, BotaoControle.A)
        assertEquals(BotaoControle.A, m.botao(AcaoControle.RECENTRALIZAR))
        assertEquals(BotaoControle.A, m.botao(AcaoControle.SELECIONAR))  // não troca: tipos diferentes
        assertEquals(BotaoControle.START, m.botao(AcaoControle.MENU))
    }

    @Test
    fun textoIdaEVolta() {
        val m = MapeamentoControle()
        m.atribuir(AcaoControle.VOLTAR, BotaoControle.X)
        m.atribuir(AcaoControle.RECENTRALIZAR, BotaoControle.SELECT)
        assertEquals(m, MapeamentoControle.deTexto(m.paraTexto()))
    }

    @Test
    fun textoIlegivelFicaNoPadrao() {
        assertEquals(MapeamentoControle(), MapeamentoControle.deTexto(null))
        assertEquals(MapeamentoControle(), MapeamentoControle.deTexto("lixo;SELECIONAR=NADA;=;X=Y"))
        val parcial = MapeamentoControle.deTexto("VOLTAR=Y")
        assertEquals(BotaoControle.Y, parcial.botao(AcaoControle.VOLTAR))
        assertEquals(BotaoControle.A, parcial.botao(AcaoControle.SELECIONAR))
    }

    @Test
    fun nomesPlayStationEXbox() {
        val ps = EstiloControle.PLAYSTATION
        val xbox = EstiloControle.XBOX
        assertEquals("✕", MapeamentoControle.nome(BotaoControle.A, ps))
        assertEquals("◯", MapeamentoControle.nome(BotaoControle.B, ps))
        assertEquals("□", MapeamentoControle.nome(BotaoControle.X, ps))
        assertEquals("△", MapeamentoControle.nome(BotaoControle.Y, ps))
        assertEquals("Options", MapeamentoControle.nome(BotaoControle.START, ps))
        assertEquals("A", MapeamentoControle.nome(BotaoControle.A, xbox))
        assertEquals("Menu", MapeamentoControle.nome(BotaoControle.START, xbox))
        assertEquals("LT", MapeamentoControle.nome(BotaoControle.L2, xbox))
        // Todo botão tem nome nos dois estilos.
        for (b in BotaoControle.entries) for (e in EstiloControle.entries) {
            assertTrue(MapeamentoControle.nome(b, e).isNotBlank())
        }
    }
}

class InterpretadorControleTest {
    private val i = InterpretadorControle(MapeamentoControle(), duracaoSegurarMs = 1000)

    @Test
    fun botaoSoDeApertarDisparaNaHora() {
        assertEquals(listOf(AcaoControle.SELECIONAR), i.botao(BotaoControle.A, true, 0))
        assertEquals(emptyList<AcaoControle>(), i.botao(BotaoControle.A, false, 50))
    }

    @Test
    fun optionsCurtoAbreOMenuAoSoltar() {
        assertEquals(emptyList<AcaoControle>(), i.botao(BotaoControle.START, true, 0))
        assertEquals(emptyList<AcaoControle>(), i.verificar(500))
        assertEquals(listOf(AcaoControle.MENU), i.botao(BotaoControle.START, false, 600))
    }

    @Test
    fun segurarOptionsRecentralizaUmaVezESemMenu() {
        i.botao(BotaoControle.START, true, 0)
        assertEquals(1000L, i.proximaVerificacaoMs())
        assertEquals(emptyList<AcaoControle>(), i.verificar(999))
        assertEquals(listOf(AcaoControle.RECENTRALIZAR), i.verificar(1000))
        assertEquals(emptyList<AcaoControle>(), i.verificar(3000))  // uma vez só
        assertNull(i.proximaVerificacaoMs())
        assertEquals(emptyList<AcaoControle>(), i.botao(BotaoControle.START, false, 3100))
    }

    @Test
    fun soltarSemTerVerificadoDepoisDoTempoNaoAbreOMenu() {
        // Se o aviso de 1 s atrasar, soltar depois do tempo não pode virar "menu".
        i.botao(BotaoControle.START, true, 0)
        assertEquals(emptyList<AcaoControle>(), i.botao(BotaoControle.START, false, 1200))
    }

    @Test
    fun botaoSemAcaoNaoFazNada() {
        assertEquals(emptyList<AcaoControle>(), i.botao(BotaoControle.Y, true, 0))
        assertEquals(emptyList<AcaoControle>(), i.botao(BotaoControle.Y, false, 2000))
        assertNull(i.proximaVerificacaoMs())
    }

    @Test
    fun segurarSozinhoNumBotaoDisparaNoTempo() {
        val m = MapeamentoControle().apply { atribuir(AcaoControle.RECENTRALIZAR, BotaoControle.SELECT) }
        val j = InterpretadorControle(m)
        assertEquals(emptyList<AcaoControle>(), j.botao(BotaoControle.SELECT, true, 0))
        assertEquals(listOf(AcaoControle.RECENTRALIZAR), j.verificar(1000))
        assertEquals(emptyList<AcaoControle>(), j.botao(BotaoControle.SELECT, false, 1500))
        // Options agora só tem o menu: dispara na hora.
        assertEquals(listOf(AcaoControle.MENU), j.botao(BotaoControle.START, true, 2000))
    }

    @Test
    fun soltarTudoEsquece() {
        i.botao(BotaoControle.START, true, 0)
        i.soltarTudo()
        assertEquals(emptyList<AcaoControle>(), i.verificar(5000))
        assertEquals(emptyList<AcaoControle>(), i.botao(BotaoControle.START, false, 5000))
    }
}
