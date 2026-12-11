cmake_minimum_required(VERSION 3.22.1)
project(PlantasVsZombies LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Android: Kotlin controla la app y este .so expone el motor compartido por JNI.
if(ANDROID)
    add_library(pvz_android SHARED
        Engine.cpp
        app/src/main/cpp/NativeBridge.cpp
    )
    target_include_directories(pvz_android PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_options(pvz_android PRIVATE -Wall -Wextra)
    return()
endif()

# Escritorio: el mismo motor queda disponible como biblioteca y se conserva
# el juego de consola original mientras desarrollamos su nueva interfaz.
add_library(pvz_engine STATIC Engine.cpp)
target_include_directories(pvz_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(pvz_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_executable(pvz
    main.cpp
    JuegoArchivos/Juego.cpp
    TableroArchivos/Tablero.cpp
    PlantasArchivos/Planta.cpp
    PlantasArchivos/Girasol.cpp
    PlantasArchivos/Cactus.cpp
    PlantasArchivos/CherryBomb.cpp
    PlantasArchivos/PlantaHielo.cpp
    PlantasArchivos/SetaDefensiva.cpp
    ZombiesArchivos/Zombie.cpp
    ZombiesArchivos/ZombieCasco.cpp
    ZombiesArchivos/ZombieCongelado.cpp
    ZombiesArchivos/ZombieRapido.cpp
    ZombiesArchivos/ZombieSaltador.cpp
    ZombiesArchivos/ZombieYeti.cpp
    SistemaGuardadoArchivos/SistemaGuardado.cpp
)
target_compile_features(pvz PRIVATE cxx_std_17)

include(CTest)
if(BUILD_TESTING)
    add_executable(pvz_engine_smoke_test tests/EngineSmoke.cpp)
    target_link_libraries(pvz_engine_smoke_test PRIVATE pvz_engine)
    add_test(NAME pvz_engine_smoke_test COMMAND pvz_engine_smoke_test)
endif()
