package com.androvr

import android.os.Build
import org.junit.AssumptionViolatedException
import org.junit.rules.TestRule
import org.junit.runner.Description
import org.junit.runners.model.Statement

/**
 * O emulador do PC da rede (x86_64, decisão do usuário em 2026-12-18) roda a suíte, mas não serve
 * para medir desempenho (a meta de 60 qps vale no Redmi) e os eventos de controle/toque injetados
 * não chegam à janela do app nele. Esses testes ficam marcados com [PularNoEmulador]: no emulador
 * saem como "pulados" no resumo; nos celulares continuam rodando normalmente.
 */
object Emulador {
    val ativo: Boolean by lazy {
        Build.HARDWARE in setOf("ranchu", "goldfish") || Build.PRODUCT.startsWith("sdk_") ||
            Build.FINGERPRINT.startsWith("generic")
    }
}

/** Teste (ou classe inteira) que não roda no emulador; [motivo] aparece no resultado. */
@Target(AnnotationTarget.FUNCTION, AnnotationTarget.CLASS)
@Retention(AnnotationRetention.RUNTIME)
annotation class PularNoEmulador(val motivo: String)

/** Usar como `@get:Rule val emulador = RegraEmulador()` na classe de teste. */
class RegraEmulador : TestRule {
    override fun apply(base: Statement, descricao: Description): Statement = object : Statement() {
        override fun evaluate() {
            val marca = descricao.getAnnotation(PularNoEmulador::class.java)
                ?: descricao.testClass?.getAnnotation(PularNoEmulador::class.java)
            if (marca != null && Emulador.ativo) throw AssumptionViolatedException("emulador: ${marca.motivo}")
            base.evaluate()
        }
    }
}
