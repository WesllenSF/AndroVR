// Módulo :cardboard — parte Java do Cardboard SDK v1.36.0 (leitor de QR code dos óculos,
// parâmetros da tela e do aparelho). A parte C++ é compilada dentro da libandrovr.so
// (ver core/src/main/cpp/CMakeLists.txt).
import com.google.protobuf.gradle.proto

plugins {
    alias(libs.plugins.android.library)
    alias(libs.plugins.protobuf)
}

android {
    namespace = "com.google.cardboard.sdk"
    compileSdk = libs.versions.compileSdk.get().toInt()

    defaultConfig {
        minSdk = libs.versions.minSdk.get().toInt()
        consumerProguardFiles("sdk/proguard-rules.pro")
    }

    sourceSets {
        getByName("main") {
            manifest.srcFile("sdk/qrcode/android/AndroidManifest.xml")
            java.srcDirs(
                "sdk/qrcode/android/java",
                "sdk/device_params/android/java",
                "sdk/screen_params/android/java",
                "sdk/java_utils/android/java",
            )
            res.srcDirs("sdk/qrcode/android/res")
            proto { srcDir("proto") }
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
}

protobuf {
    protoc { artifact = libs.protobuf.protoc.get().toString() }
    generateProtoTasks {
        all().configureEach {
            builtins {
                create("java") { option("lite") }
            }
        }
    }
}

dependencies {
    implementation(libs.androidx.appcompat)
    implementation(libs.material)
    implementation(libs.play.services.vision)
    implementation(libs.protobuf.javalite)
    implementation(libs.jspecify)
}
