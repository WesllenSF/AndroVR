#pragma once

namespace androvr {

/** Como os dois olhos são desenhados. */
enum class ModoEstereo {
    Automatico = 0,  // multiview se o aparelho suportar, senão sequencial
    Sequencial = 1,  // um olho de cada vez (funciona em qualquer aparelho)
    Multiview = 2,   // os dois olhos numa passada só (extensão GL_OVR_multiview)
};

struct SuporteMultiview {
    bool multiview = false;   // GL_OVR_multiview
    bool multiview2 = false;  // GL_OVR_multiview2
    int maxVisoes = 0;        // GL_MAX_VIEWS_OVR (precisa ser >= 2)
    bool disponivel() const { return (multiview || multiview2) && maxVisoes >= 2; }
};

/** true se [nome] aparece como item inteiro na lista de extensões (separada por espaços). */
bool temExtensao(const char* lista, const char* nome);

/** Lê o suporte a multiview da lista de glGetString(GL_EXTENSIONS); maxVisoes fica 0. */
SuporteMultiview lerSuporteMultiview(const char* extensoes);

/** Modo que vai ser usado de fato: nunca devolve Automatico; sem suporte, cai no Sequencial. */
ModoEstereo escolherModo(ModoEstereo preferencia, const SuporteMultiview& suporte);

const char* nomeModo(ModoEstereo modo);

}  // namespace androvr
