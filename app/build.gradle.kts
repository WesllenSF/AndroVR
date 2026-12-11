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
        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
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
        afterEvaluate {
            tasks.named("assemble${nome.replaceFirstChar { it.uppercase() }}") { finalizedBy(copiar) }
        }
    }
}
