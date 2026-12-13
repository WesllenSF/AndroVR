# Diz se a tela de bloqueio está aparecendo, a partir da saída de
# `adb shell dumpsys window; adb shell dumpsys window policy` (lida da entrada padrão).
# Retorna 0 se estiver bloqueada.
# BUG-006: o Android 13 escreve `isKeyguardShowing=true` (dumpsys window); o Android 10/MIUI
# escreve `mIsShowing=true` (dumpsys window policy, KeyguardStateMonitor). Não usar
# `showingAndNotOccluded`: no MIUI ele continua `true` depois de desbloquear.
tela_bloqueada() {
    grep -qE "isKeyguardShowing=true|mIsShowing=true"
}
