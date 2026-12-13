#include "nucleo/modo_estereo.h"

#include <cstring>

namespace androvr {

bool temExtensao(const char* lista, const char* nome) {
    if (lista == nullptr || nome == nullptr || *nome == '\0') return false;
    const size_t tamanho = std::strlen(nome);
    for (const char* p = lista; (p = std::strstr(p, nome)) != nullptr; p += tamanho) {
        const bool inicioOk = p == lista || p[-1] == ' ';
        const bool fimOk = p[tamanho] == '\0' || p[tamanho] == ' ';
        if (inicioOk && fimOk) return true;
    }
    return false;
}

SuporteMultiview lerSuporteMultiview(const char* extensoes) {
    SuporteMultiview s;
    s.multiview = temExtensao(extensoes, "GL_OVR_multiview");
    s.multiview2 = temExtensao(extensoes, "GL_OVR_multiview2");
    return s;
}

ModoEstereo escolherModo(ModoEstereo preferencia, const SuporteMultiview& suporte) {
    if (preferencia == ModoEstereo::Sequencial) return ModoEstereo::Sequencial;
    return suporte.disponivel() ? ModoEstereo::Multiview : ModoEstereo::Sequencial;
}

const char* nomeModo(ModoEstereo modo) {
    switch (modo) {
        case ModoEstereo::Automatico: return "automático";
        case ModoEstereo::Sequencial: return "sequencial";
        case ModoEstereo::Multiview: return "multiview";
    }
    return "?";
}

}  // namespace androvr
