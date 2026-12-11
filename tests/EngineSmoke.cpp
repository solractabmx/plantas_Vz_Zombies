#include "../Engine.h"
#include <cassert>

int main() {
    pvz::GameEngine game(1234);
    auto initial = game.snapshot();
    assert(initial.status == pvz::GameStatus::Running);
    assert(initial.sun == 50);

    assert(game.placePlant(pvz::PlantType::Sunflower, 0, 0));
    assert(game.snapshot().occupied[0][0]);
    assert(!game.placePlant(pvz::PlantType::Cactus, 0, 0));
    assert(!game.placePlant(pvz::PlantType::Cactus, -1, 0));
    assert(game.removePlant(0, 0));
    assert(!game.snapshot().occupied[0][0]);

    for (int i = 0; i < 8; ++i) game.nextTurn();
    assert(game.snapshot().turn == 8);
    return 0;
}
