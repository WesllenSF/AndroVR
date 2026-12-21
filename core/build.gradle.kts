plugins {
    alias(libs.plugins.android.library)
}

android {
    namespace = "com.androvr.core"
    compileSdk = libs.versions.compileSdk.get().toInt()
    ndkVersion = libs.versions.ndk.get()

    defaultConfig {
        minSdk = libs.versions.minSdk.get().toInt()
        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
        ndk {
            abiFilters += listOf("arm64-v8a", "armeabi-v7a")
        }
        externalNativeBuild {
            cmake {
                arguments += listOf("-DANDROID_STL=c++_static")
                cppFlags += listOf("-std=c++20")
            }
        }
    }

    buildTypes {
        // Emulador x86_64 do PC da rede (decisão do usuário, 2026-12-18): só a depuração leva
        // x86_64; o APK de lançamento continua só ARM, que é o que os celulares usam.
        debug {
            ndk {
                abiFilters += listOf("x86_64")
            }
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = libs.versions.cmake.get()
        }
    }

    // As mesmas imagens de referência dos testes C++ no PC são usadas nos testes no celular.
    sourceSets {
        getByName("androidTest") {
            assets.srcDirs("src/test/referencias")
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
}

dependencies {
    // As classes Java do Cardboard são chamadas pelo C++ via JNI.
    api(project(":cardboard"))
    testImplementation(libs.junit)
    androidTestImplementation(libs.androidx.test.ext.junit)
    androidTestImplementation(libs.androidx.test.runner)
    androidTestImplementation(libs.androidx.test.core)
}
