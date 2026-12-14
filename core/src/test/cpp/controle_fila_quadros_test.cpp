#include "nucleo/controle_fila_quadros.h"

#include <gtest/gtest.h>

using androvr::ControleFilaQuadros;

namespace {
constexpr int64_t kMs = 1'000'000;
constexpr int64_t kPeriodo = 16'666'667;  // 60 Hz

/** Registra [n] amostras iguais; devolve quantas pediram pulo. */
int registrar(ControleFilaQuadros& c, int n, int64_t atraso) {
    int pulos = 0;
    for (int i = 0; i < n; ++i) pulos += c.registrar(atraso, kPeriodo) ? 1 : 0;
    return pulos;
}
}  // namespace

/** Primeira janela (com o pulo de sondagem) e as amostras descartadas depois dele. */
void comecar(ControleFilaQuadros& c, int64_t atraso) {
    EXPECT_EQ(registrar(c, 30, atraso), 1);  // sondagem
    registrar(c, 6, atraso);                 // quadros que já estavam na fila
}

TEST(ControleFilaQuadros, SemFilaSoSondaUmaVez) {
    ControleFilaQuadros c(30, 6);
    comecar(c, 31 * kMs);
    EXPECT_EQ(registrar(c, 300, 31 * kMs), 0);
    EXPECT_EQ(c.patamarNs(), 31 * kMs);
    EXPECT_EQ(c.pulos(), 1);
}

TEST(ControleFilaQuadros, PrecisaDeUmaJanelaCompleta) {
    ControleFilaQuadros c(30);
    EXPECT_EQ(registrar(c, 29, 31 * kMs), 0);
    EXPECT_EQ(c.patamarNs(), -1);
}

TEST(ControleFilaQuadros, SobraDesdeOPrimeiroQuadroSaiNaSondagem) {
    ControleFilaQuadros c(30, 6);
    comecar(c, 48 * kMs);  // parecia o patamar
    EXPECT_EQ(registrar(c, 300, 31 * kMs), 0);
    EXPECT_EQ(c.patamarNs(), 31 * kMs);
}

TEST(ControleFilaQuadros, QuadroASobraNaFilaPedeUmPulo) {
    ControleFilaQuadros c(30, 6);
    comecar(c, 31 * kMs);
    registrar(c, 30, 31 * kMs);                // patamar confirmado: 31 ms
    EXPECT_EQ(registrar(c, 30, 48 * kMs), 1);  // um período a mais: pula uma vez
    EXPECT_EQ(registrar(c, 6 + 300, 31 * kMs), 0);
    EXPECT_EQ(c.patamarNs(), 31 * kMs);
    EXPECT_EQ(c.pulos(), 2);
}

TEST(ControleFilaQuadros, VariacaoPequenaNaoPula) {
    ControleFilaQuadros c(30, 6);
    comecar(c, 31 * kMs);
    EXPECT_EQ(registrar(c, 300, 38 * kMs), 0);  // menos de meio período acima
}

TEST(ControleFilaQuadros, PuloSemEfeitoAceitaOPatamarNovo) {
    ControleFilaQuadros c(30, 6);
    comecar(c, 31 * kMs);
    registrar(c, 30, 31 * kMs);
    EXPECT_EQ(registrar(c, 30, 48 * kMs), 1);
    // O atraso continua em 48 ms depois do pulo: não é fila, é o aparelho. Não pula de novo.
    EXPECT_EQ(registrar(c, 6 + 300, 48 * kMs), 0);
    EXPECT_EQ(c.patamarNs(), 48 * kMs);
}

TEST(ControleFilaQuadros, DuasSobrasSaemEmDoisPulos) {
    ControleFilaQuadros c(30, 6);
    comecar(c, 31 * kMs);
    registrar(c, 30, 31 * kMs);
    EXPECT_EQ(registrar(c, 30, 65 * kMs), 1);
    EXPECT_EQ(registrar(c, 6 + 30, 48 * kMs), 1);  // baixou um período: ainda sobra um
    EXPECT_EQ(registrar(c, 6 + 300, 31 * kMs), 0);
}

TEST(ControleFilaQuadros, SuperficieNovaSondaDeNovoELembraOPatamar) {
    ControleFilaQuadros c(30, 6);
    comecar(c, 31 * kMs);
    c.recomecar();
    EXPECT_EQ(registrar(c, 30, 48 * kMs), 1);  // sondagem da superfície nova
    EXPECT_EQ(registrar(c, 6 + 300, 31 * kMs), 0);
    EXPECT_EQ(c.patamarNs(), 31 * kMs);
}
