# Aplicación Android Kotlin

Esta rama incorpora una aplicación Android con Kotlin y Jetpack Compose. El motor de reglas continúa en C++17 y se conecta con Kotlin mediante JNI/NDK.

## Identificador
- Namespace / applicationId: `com.solractabmx.pvz`

## Abrir y compilar
1. Clona esta rama: `android-engine-foundation`.
2. Abre la carpeta raíz del repositorio en Android Studio o en un IDE Android compatible con proyectos Gradle.
3. Usa JDK 17.
4. Instala Android SDK Platform 35, Android SDK Build-Tools, NDK y CMake 3.22.1 desde el administrador de SDK.
5. Sincroniza Gradle y ejecuta la configuración `app`.

El módulo Android se configura en `app/build.gradle.kts`. CMake detecta `ANDROID` y genera la biblioteca compartida `libpvz_android.so`; en escritorio conserva el ejecutable de consola y las pruebas C++.

## Arquitectura
- `app/src/main/java/com/solractabmx/pvz/`: aplicación Kotlin y puente JNI.
- `app/src/main/cpp/NativeBridge.cpp`: exportaciones JNI.
- `Engine.h` y `Engine.cpp`: motor de juego portable compartido.
- `CMakeLists.txt`: selección de biblioteca Android o compilación de escritorio.

## Estado
Esta es la primera base funcional de integración: pantalla Compose, tablero táctil inicial, selección y colocación/eliminación de plantas, avance manual de turnos y reinicio. Todavía faltan animaciones, arte definitivo, audio, guardado persistente y pruebas en dispositivo físico. La compilación Android debe validarse en un entorno con SDK/NDK instalados.
