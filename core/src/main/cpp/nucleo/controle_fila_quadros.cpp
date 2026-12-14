#include "nucleo/controle_fila_quadros.h"

#include <algorithm>

namespace androvr {

bool ControleFilaQuadros::registrar(int64_t atrasoNs, int64_t periodoNs) {
    if (ignorar_ > 0) {
        --ignorar_;
        return false;
    }
    amostras_.push_back(atrasoNs);
    if (amostras_.size() < janela_) return false;

    std::nth_element(amostras_.begin(), amostras_.begin() + amostras_.size() / 2, amostras_.end());
    const int64_t mediana = amostras_[amostras_.size() / 2];
    amostras_.clear();
    const int64_t meioPeriodo = periodoNs / 2;

    if (medianaAntesDoPulo_ >= 0) {
        // Primeira janela depois de um pulo: se o atraso não baixou, o patamar mudou de verdade.
        if (mediana > medianaAntesDoPulo_ - meioPeriodo) patamar_ = mediana;
        medianaAntesDoPulo_ = -1;
    }
    if (patamar_ < 0 || mediana < patamar_) patamar_ = mediana;
    const bool sondagem = sondar_;
    sondar_ = false;
    if (sondagem || mediana > patamar_ + meioPeriodo) {
        medianaAntesDoPulo_ = mediana;
        ignorar_ = descarte_;
        ++pulos_;
        return true;
    }
    return false;
}

}  // namespace androvr
