#pragma once
// Testes de imagem de referência (ver docs/testes-imagem-referencia.md).

#include <gtest/gtest.h>

#include <string>

#include "nucleo/imagem.h"

namespace androvr::teste {

/**
 * Compara [obtida] com core/src/test/referencias/<nome>.png.
 * - Diferente ou sem referência: grava <nome>.obtida.png e <nome>.diferencas.png em
 *   build/testes-cpp/referencias-falhas/ e falha.
 * - Com a variável de ambiente ATUALIZAR_REFERENCIAS=1: grava a obtida como nova referência
 *   e passa (a nova imagem precisa ser conferida e aprovada antes do commit).
 */
::testing::AssertionResult confereReferencia(const std::string& nome, const Imagem& obtida,
                                             const Tolerancia& tolerancia = {});

bool salvarPng(const std::string& caminho, const Imagem& imagem);
bool carregarPng(const std::string& caminho, Imagem* imagem);

}  // namespace androvr::teste
