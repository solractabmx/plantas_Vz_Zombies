#include <jni.h>
#include <cstdint>
#include <vector>
#include "Engine.h"

static pvz::GameEngine* getEngine(jlong h) {
    return reinterpret_cast<pvz::GameEngine*>(static_cast<intptr_t>(h));
}
extern "C" JNIEXPORT jlong JNICALL
Java_com_solractabmx_pvz_NativeBridge_nativeCreate(JNIEnv*, jobject) {
    return static_cast<jlong>(reinterpret_cast<intptr_t>(new pvz::GameEngine()));
}
extern "C" JNIEXPORT void JNICALL
Java_com_solractabmx_pvz_NativeBridge_nativeDestroy(JNIEnv*, jobject, jlong h) { delete getEngine(h); }
extern "C" JNIEXPORT void JNICALL
Java_com_solractabmx_pvz_NativeBridge_nativeStartNewGame(JNIEnv*, jobject, jlong h) {
    if (auto* g = getEngine(h)) g->startNewGame();
}
extern "C" JNIEXPORT jboolean JNICALL
Java_com_solractabmx_pvz_NativeBridge_nativePlacePlant(JNIEnv*, jobject, jlong h, jint type, jint row, jint col) {
    auto* g = getEngine(h);
    if (!g || type < 0 || type > 4) return JNI_FALSE;
    return g->placePlant(static_cast<pvz::PlantType>(type), row, col) ? JNI_TRUE : JNI_FALSE;
}
extern "C" JNIEXPORT jboolean JNICALL
Java_com_solractabmx_pvz_NativeBridge_nativeRemovePlant(JNIEnv*, jobject, jlong h, jint row, jint col) {
    auto* g = getEngine(h);
    return g && g->removePlant(row, col) ? JNI_TRUE : JNI_FALSE;
}
extern "C" JNIEXPORT void JNICALL
Java_com_solractabmx_pvz_NativeBridge_nativeNextTurn(JNIEnv*, jobject, jlong h) {
    if (auto* g = getEngine(h)) g->nextTurn();
}
extern "C" JNIEXPORT jintArray JNICALL
Java_com_solractabmx_pvz_NativeBridge_nativeSnapshot(JNIEnv* env, jobject, jlong h) {
    auto* g = getEngine(h);
    if (!g) return env->NewIntArray(0);
    const auto s = g->snapshot();
    std::vector<jint> v;
    v.reserve(8 + pvz::kRows * pvz::kColumns * 3 + 1 + s.zombies.size() * 7);
    v.insert(v.end(), {static_cast<jint>(s.status), s.sun, s.wave, s.turn, s.points,
        s.zombiesKilled, s.damageReceived, s.zombiesRemainingToSpawn});
    for (int r=0; r<pvz::kRows; ++r) for (int c=0; c<pvz::kColumns; ++c) {
        if (!s.occupied[r][c]) v.insert(v.end(), {0,0,0});
        else { const auto& p=s.plants[r][c]; v.insert(v.end(), {static_cast<jint>(p.type)+1,p.health,p.maxHealth}); }
    }
    v.push_back(static_cast<jint>(s.zombies.size()));
    for (const auto& z : s.zombies) v.insert(v.end(), {static_cast<jint>(z.type),z.row,z.column,z.health,z.maxHealth,z.slowed?1:0,z.hasPole?1:0});
    jintArray out=env->NewIntArray(static_cast<jsize>(v.size()));
    if (out) env->SetIntArrayRegion(out,0,static_cast<jsize>(v.size()),v.data());
    return out;
}
