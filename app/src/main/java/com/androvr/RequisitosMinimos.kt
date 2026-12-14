package com.androvr

import android.app.ActivityManager
import android.content.Context
import android.hardware.Sensor
import android.hardware.SensorManager
import android.os.Build

/**
 * Requisitos mínimos do AndroVR (docs/PLANEJAMENTO.md): Android 8.0, OpenGL ES 3.0 e giroscópio.
 * O Android 8 já é barrado na instalação (minSdk 26); a conferência aqui é uma segunda garantia.
 *
 * A decisão é pura (sem Android) para ser testada no PC; [doAparelho] lê o aparelho.
 */
data class RequisitosMinimos(
    val versaoSdk: Int,
    /** Versão do OpenGL ES como o Android informa: 0xMMMMmmmm (3.0 = 0x00030000). */
    val versaoGlEs: Int,
    val temGiroscopio: Boolean,
) {
    /** O que falta, em frases curtas para o usuário; vazio = atende a tudo. */
    fun faltas(): List<String> = buildList {
        if (versaoSdk < SDK_MINIMO) add("Android 8.0 ou mais novo")
        if (versaoGlEs < GL_ES_MINIMO) {
            add("OpenGL ES 3.0 (este aparelho tem ${versaoGlEs ushr 16}.${versaoGlEs and 0xFFFF})")
        }
        if (!temGiroscopio) add("giroscópio (sem ele, a imagem não acompanha a cabeça)")
    }

    companion object {
        const val SDK_MINIMO = 26  // Android 8.0
        const val GL_ES_MINIMO = 0x00030000

        fun doAparelho(contexto: Context): RequisitosMinimos {
            val atividades = contexto.getSystemService(ActivityManager::class.java)
            val sensores = contexto.getSystemService(SensorManager::class.java)
            return RequisitosMinimos(
                versaoSdk = Build.VERSION.SDK_INT,
                versaoGlEs = atividades.deviceConfigurationInfo.reqGlEsVersion,
                temGiroscopio = sensores?.getDefaultSensor(Sensor.TYPE_GYROSCOPE) != null,
            )
        }

        /** Texto do aviso mostrado na abertura quando falta algo. */
        fun mensagem(faltas: List<String>): String =
            "Este aparelho não atende aos requisitos mínimos do AndroVR. Falta:\n\n" +
                faltas.joinToString("\n") { "• $it" } +
                "\n\nVocê pode continuar, mas o app pode não funcionar direito."
    }
}
