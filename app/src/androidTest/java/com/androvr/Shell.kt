package com.androvr

import android.app.Instrumentation
import android.os.ParcelFileDescriptor

/** Roda um comando com permissão de shell (adb) pelo UiAutomation e devolve a saída. */
fun Instrumentation.comandoShell(comando: String): String =
    ParcelFileDescriptor.AutoCloseInputStream(uiAutomation.executeShellCommand(comando)).use {
        it.readBytes().decodeToString().trim()
    }
