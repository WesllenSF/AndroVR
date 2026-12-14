#include "nucleo/estatistica_quadros.h"

#include <algorithm>
#include <cmath>

namespace androvr {

namespace {
// Uns 30 minutos a 60 qps: a medição nunca cresce sem limite.
constexpr size_t kMaximoIntervalos = 120'000;
}

void EstatisticaQuadros::iniciar(double hzTela) {
    medindo_ = true;
    periodoNs_ = hzTela > 0 ? 1e9 / hzTela : 1e9 / 60;
    primeiro_ = ultimo_ = -1;
    intervalos_.clear();
    intervalos_.reserve(4096);
}

void EstatisticaQuadros::registrar(int64_t agoraNs) {
    if (!medindo_) return;
    if (ultimo_ >= 0 && intervalos_.size() < kMaximoIntervalos) {
        intervalos_.push_back(agoraNs - ultimo_);
    } else if (ultimo_ < 0) {
        primeiro_ = agoraNs;
    }
    ultimo_ = agoraNs;
}

ResumoQuadros EstatisticaQuadros::resumo() const {
    ResumoQuadros r;
    if (intervalos_.empty()) return r;
    std::vector<int64_t> ordenados = intervalos_;
    std::sort(ordenados.begin(), ordenados.end());
    const auto ms = [](int64_t ns) { return static_cast<double>(ns) / 1e6; };
    // Percentil pelo "posto mais próximo": o menor valor com pelo menos p% dos dados até ele.
    const auto percentil = [&](double p) {
        const size_t posto = static_cast<size_t>(std::ceil(p / 100.0 * ordenados.size()));
        return ordenados[std::clamp<size_t>(posto, 1, ordenados.size()) - 1];
    };
    r.quadros = static_cast<int64_t>(intervalos_.size());
    int64_t soma = 0;
    for (int64_t i : intervalos_) soma += i;
    r.segundos = static_cast<double>(soma) / 1e9;
    r.qpsMedio = r.segundos > 0 ? static_cast<double>(r.quadros) / r.segundos : 0;
    r.medianaMs = ms(percentil(50));
    r.p99Ms = ms(percentil(99));
    r.piorMs = ms(ordenados.back());
    const double limite = 1.5 * periodoNs_;
    r.atrasados = std::count_if(intervalos_.begin(), intervalos_.end(),
                                [&](int64_t i) { return static_cast<double>(i) > limite; });
    return r;
}

}  // namespace androvr
