#include "nucleo/medidor_latencia.h"

#include <algorithm>
#include <cmath>

namespace androvr {

namespace {
/** Percentil pelo "posto mais próximo" num vetor ordenado e não vazio. */
int64_t percentil(const std::vector<int64_t>& ordenados, double p) {
    const size_t posto = static_cast<size_t>(std::ceil(p / 100.0 * ordenados.size()));
    return ordenados[std::clamp<size_t>(posto, 1, ordenados.size()) - 1];
}
}  // namespace

void MedidorLatencia::quadroEnviado(uint64_t id, int64_t poseNs) {
    pendentes_.push_back({id, poseNs});
    while (pendentes_.size() > kMaximoPendentes) pendentes_.pop_front();
}

void MedidorLatencia::consultar(const std::function<int64_t(uint64_t)>& momentoNaTela,
                                const std::function<void(int64_t)>& aoMedir) {
    for (auto it = pendentes_.begin(); it != pendentes_.end();) {
        const int64_t naTela = momentoNaTela(it->id);
        if (naTela == kPendente) {
            ++it;
            continue;
        }
        if (naTela >= 0) {
            const int64_t atraso = naTela - it->poseNs;
            if (atraso > 0 && atraso < kAtrasoMaximoNs) {
                registrar(atraso);
                if (aoMedir) aoMedir(atraso);
            }
        }
        it = pendentes_.erase(it);
    }
}

void MedidorLatencia::registrar(int64_t atrasoNs) {
    recentes_.push_back(atrasoNs);
    while (recentes_.size() > maxRecentes_) recentes_.pop_front();
    if (sessaoAtiva_ && sessao_.size() < kMaximoSessao) sessao_.push_back(atrasoNs);
}

int64_t MedidorLatencia::medianaRecenteNs(size_t minimo) const {
    if (recentes_.empty() || recentes_.size() < minimo) return -1;
    std::vector<int64_t> ordenados(recentes_.begin(), recentes_.end());
    std::sort(ordenados.begin(), ordenados.end());
    return percentil(ordenados, 50);
}

void MedidorLatencia::iniciarSessao() {
    sessao_.clear();
    sessaoAtiva_ = true;
}

ResumoLatencia MedidorLatencia::resumoSessao() const {
    ResumoLatencia r;
    if (sessao_.empty()) return r;
    std::vector<int64_t> ordenados = sessao_;
    std::sort(ordenados.begin(), ordenados.end());
    const auto ms = [](double ns) { return ns / 1e6; };
    double soma = 0;
    for (int64_t a : sessao_) soma += static_cast<double>(a);
    r.amostras = static_cast<int64_t>(sessao_.size());
    r.mediaMs = ms(soma / static_cast<double>(sessao_.size()));
    r.medianaMs = ms(static_cast<double>(percentil(ordenados, 50)));
    r.p99Ms = ms(static_cast<double>(percentil(ordenados, 99)));
    r.piorMs = ms(static_cast<double>(ordenados.back()));
    return r;
}

}  // namespace androvr
