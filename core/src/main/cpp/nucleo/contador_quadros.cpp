#include "nucleo/contador_quadros.h"

#include <algorithm>

namespace androvr {

void ContadorQuadros::registrar(int64_t agoraNs) {
    ++total_;
    tempos_.push_back(agoraNs);
    while (tempos_.size() > 2 && agoraNs - tempos_.front() > janelaNs_) tempos_.pop_front();
}

double ContadorQuadros::qps() const {
    if (tempos_.size() < 2) return 0.0;
    const int64_t duracao = tempos_.back() - tempos_.front();
    if (duracao <= 0) return 0.0;
    return static_cast<double>(tempos_.size() - 1) * 1e9 / static_cast<double>(duracao);
}

double ContadorQuadros::piorQuadroMs() const {
    int64_t pior = 0;
    for (size_t i = 1; i < tempos_.size(); ++i) pior = std::max(pior, tempos_[i] - tempos_[i - 1]);
    return static_cast<double>(pior) / 1e6;
}

}  // namespace androvr
