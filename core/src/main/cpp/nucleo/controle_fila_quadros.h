#pragma once

#include <cstdint>
#include <vector>

namespace androvr {

/**
 * Esvazia a fila de quadros da superfície (BUG-009). Desenhando um quadro por atualização da
 * tela, um quadro que sobrar na fila (ao criar a superfície, por exemplo) fica lá para sempre e
 * soma um período inteiro ao atraso pose → tela. Este controle olha o atraso medido: se a
 * mediana de uma janela de amostras passa do menor patamar já visto em mais de meio período,
 * pede para pular uma atualização (a tela repete um quadro uma vez e a sobra sai).
 *
 * Se o pulo não baixar o atraso, o patamar novo é aceito (não fica pulando à toa num aparelho
 * em que o atraso mudou de verdade). Como a sobra pode existir desde o primeiro quadro (e aí
 * pareceria o patamar), a primeira janela de cada superfície sempre faz um pulo de sondagem.
 * Puro, testado no PC.
 */
class ControleFilaQuadros {
public:
    explicit ControleFilaQuadros(size_t janela = 30, size_t descarteDepoisDoPulo = 6)
        : janela_(janela), descarte_(descarteDepoisDoPulo) {}

    /**
     * Registra uma amostra do atraso pose → tela numa tela de [periodoNs]. Devolve true quando
     * é para pular a próxima atualização da tela.
     */
    bool registrar(int64_t atrasoNs, int64_t periodoNs);

    /** Menor patamar de atraso aceito (-1 enquanto não há janela completa). */
    int64_t patamarNs() const { return patamar_; }
    int64_t pulos() const { return pulos_; }

    /** Superfície nova: recomeça a janela e sonda de novo, mas lembra o patamar. */
    void recomecar() {
        amostras_.clear();
        ignorar_ = 0;
        medianaAntesDoPulo_ = -1;
        sondar_ = true;
    }

private:
    size_t janela_;
    size_t descarte_;
    std::vector<int64_t> amostras_;
    size_t ignorar_ = 0;              // amostras de quadros que já estavam na fila no pulo
    int64_t patamar_ = -1;
    int64_t medianaAntesDoPulo_ = -1;
    int64_t pulos_ = 0;
    bool sondar_ = true;
};

}  // namespace androvr
