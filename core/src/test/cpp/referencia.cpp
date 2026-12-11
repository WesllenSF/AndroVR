#include "referencia.h"

#include <cstdlib>
#include <filesystem>

#include "stb_image.h"
#include "stb_image_write.h"

namespace androvr::teste {

namespace fs = std::filesystem;

bool salvarPng(const std::string& caminho, const Imagem& imagem) {
    fs::create_directories(fs::path(caminho).parent_path());
    return stbi_write_png(caminho.c_str(), imagem.largura(), imagem.altura(), 4,
                          imagem.dados().data(), imagem.largura() * 4) != 0;
}

bool carregarPng(const std::string& caminho, Imagem* imagem) {
    int largura = 0, altura = 0, canais = 0;
    unsigned char* dados = stbi_load(caminho.c_str(), &largura, &altura, &canais, 4);
    if (dados == nullptr) return false;
    *imagem = Imagem::deRgba(largura, altura, dados);
    stbi_image_free(dados);
    return true;
}

::testing::AssertionResult confereReferencia(const std::string& nome, const Imagem& obtida,
                                             const Tolerancia& tolerancia) {
    const std::string referencia = std::string(REFERENCIAS_DIR) + "/" + nome + ".png";
    const std::string falhas = std::string(FALHAS_DIR) + "/" + nome;

    const char* atualizar = std::getenv("ATUALIZAR_REFERENCIAS");
    if (atualizar != nullptr && std::string(atualizar) == "1") {
        if (!salvarPng(referencia, obtida))
            return ::testing::AssertionFailure() << "não consegui gravar " << referencia;
        return ::testing::AssertionSuccess() << "referência atualizada: " << referencia;
    }

    Imagem esperada(1, 1);
    if (!carregarPng(referencia, &esperada)) {
        salvarPng(falhas + ".obtida.png", obtida);
        return ::testing::AssertionFailure()
               << "sem imagem de referência " << referencia << ". Imagem obtida gravada em "
               << falhas << ".obtida.png; se estiver certa, rode com ATUALIZAR_REFERENCIAS=1";
    }

    const ResultadoComparacao r = comparar(esperada, obtida, tolerancia);
    if (r.iguais(tolerancia)) return ::testing::AssertionSuccess();

    salvarPng(falhas + ".obtida.png", obtida);
    if (!r.tamanhosIguais) {
        return ::testing::AssertionFailure()
               << nome << ": tamanho diferente — esperado " << esperada.largura() << "x"
               << esperada.altura() << ", obtido " << obtida.largura() << "x"
               << obtida.altura();
    }
    salvarPng(falhas + ".diferencas.png", r.diferencas);
    return ::testing::AssertionFailure()
           << nome << ": " << r.pixelsDiferentes << " pixels diferentes (maior diferença "
           << r.maiorDiferenca << "). Veja " << falhas << ".obtida.png e .diferencas.png";
}

}  // namespace androvr::teste
