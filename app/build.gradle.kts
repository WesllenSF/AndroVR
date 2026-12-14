plugins {
    alias(libs.plugins.android.application)
}

android {
    namespace = "com.androvr"
    compileSdk = libs.versions.compileSdk.get().toInt()

    defaultConfig {
        applicationId = "com.androvr"
        minSdk = libs.versions.minSdk.get().toInt()
        targetSdk = libs.versions.targetSdk.get().toInt()
        versionCode = 1
        versionName = "0.0.1"
        testInstrumentationRunner = "com.androvr.ExecutorTestes"
    }

    buildTypes {
        release {
            isMinifyEnabled = true
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"), "proguard-rules.pro")
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
}

dependencies {
    implementation(project(":core"))
    testImplementation(libs.junit)
    androidTestImplementation(libs.androidx.test.ext.junit)
    androidTestImplementation(libs.androidx.test.runner)
    androidTestImplementation(libs.androidx.test.core)
}

// Meta de tamanho do APK (tarefa 0.5.3): < 40 MB. Todo assemble falha se passar disso.
// Para testar a conferência: -Pandrovr.limiteApkMb=1
val limiteApkMb = (findProperty("androvr.limiteApkMb") as String?)?.toDouble() ?: 40.0

// Copia o APK gerado para a pasta APK/ da raiz, como AndroVR-<versão>-<tipo>.apk
androidComponents {
    onVariants { variant ->
        val nome = variant.name
        val versao = android.defaultConfig.versionName
        val copiar = tasks.register<Copy>("copiarApk${nome.replaceFirstChar { it.uppercase() }}") {
            from(variant.artifacts.get(com.android.build.api.artifact.SingleArtifact.APK)) {
                include("*.apk")
                rename { "AndroVR-$versao-$nome.apk" }
            }
            into(rootProject.layout.projectDirectory.dir("APK"))
        }
        val sufixo = nome.replaceFirstChar { it.uppercase() }
        val limite = limiteApkMb
        val apk = rootProject.layout.projectDirectory.file("APK/AndroVR-$versao-$nome.apk").asFile
        val conferir = tasks.register("conferirTamanhoApk$sufixo") {
            outputs.upToDateWhen { false }  // confere sempre, mesmo sem recompilar
            doLast {
                val mb = apk.length() / (1024.0 * 1024.0)
                logger.lifecycle("APK ${apk.name}: %.1f MB (meta: < %.0f MB)".format(mb, limite))
                if (mb >= limite) {
                    throw GradleException("APK ${apk.name} com %.1f MB passou da meta de %.0f MB".format(mb, limite))
                }
            }
        }
        copiar.configure { finalizedBy(conferir) }
        afterEvaluate {
            tasks.named("assemble${nome.replaceFirstChar { it.uppercase() }}") { finalizedBy(copiar) }
        }
    }
}
