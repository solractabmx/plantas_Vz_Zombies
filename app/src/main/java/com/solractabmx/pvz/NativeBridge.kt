package com.solractabmx.pvz

/** JNI bridge. Snapshot: 8 header ints, 45 cells x 3 ints, zombie count, zombies x 7 ints. */
object NativeBridge {
    init { System.loadLibrary("pvz_android") }
    external fun nativeCreate(): Long
    external fun nativeDestroy(handle: Long)
    external fun nativeStartNewGame(handle: Long)
    external fun nativeSnapshot(handle: Long): IntArray
    external fun nativePlacePlant(handle: Long, type: Int, row: Int, column: Int): Boolean
    external fun nativeRemovePlant(handle: Long, row: Int, column: Int): Boolean
    external fun nativeNextTurn(handle: Long)
}
