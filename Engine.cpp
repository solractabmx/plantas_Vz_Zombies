#include "Engine.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace pvz {

struct GameEngine::Plant {
    PlantType type;
    int health;
    int maxHealth;
    int cooldown = 0;
    explicit Plant(PlantType value) : type(value), health(GameEngine::plantMaxHealth(value)), maxHealth(health) {}
};

struct GameEngine::Zombie {
    ZombieType type;
    int row;
    int column = kColumns - 1;
    int health;
    int maxHealth;
    int moveCounter = 0;
    int attackCounter = 0;
    bool slowed = false;
    bool hasPole = true;

    explicit Zombie(ZombieType value, int lane) : type(value), row(lane) {
        switch (type) {
            case ZombieType::Fast: health = 180; break;
            case ZombieType::Helmet: health = 450; break;
            case ZombieType::PoleVault: health = 220; break;
            case ZombieType::Frozen: health = 250; break;
            case ZombieType::Yeti: health = 700; break;
        }
        maxHealth = health;
    }
};

GameEngine::GameEngine(std::uint32_t seed) : random_(seed) { startNewGame(); }
GameEngine::~GameEngine() = default;
GameEngine::GameEngine(GameEngine&&) noexcept = default;
GameEngine& GameEngine::operator=(GameEngine&&) noexcept = default;

void GameEngine::emit(EventType type, const std::string& message, int row, int column, int value) {
    events_.push_back({type, message, row, column, value});
}

int GameEngine::plantCost(PlantType type) noexcept {
    switch (type) {
        case PlantType::Sunflower: return 50;
        case PlantType::DefensiveMushroom: return 50;
        case PlantType::Cactus: return 100;
        case PlantType::IcePlant: return 225;
        case PlantType::CherryBomb: return 150;
    }
    return 0;
}

int GameEngine::plantMaxHealth(PlantType type) noexcept {
    switch (type) {
        case PlantType::Sunflower: return 80;
        case PlantType::DefensiveMushroom: return 300;
        case PlantType::Cactus: return 120;
        case PlantType::IcePlant: return 100;
        case PlantType::CherryBomb: return 100;
    }
    return 1;
}

void GameEngine::startNewGame() {
    for (auto& row : board_) for (auto& cell : row) cell.reset();
    zombies_.clear();
    events_.clear();
    status_ = GameStatus::Running;
    sun_ = 50;
    wave_ = 0;
    turn_ = 0;
    waveTurn_ = 0;
    spawnedThisWave_ = 0;
    killed_ = 0;
    damageReceived_ = 0;
    sunCounter_ = 0;
    preparationTurns_ = 5;
    emit(EventType::Info, "Partida nueva. Defiende tu casa durante cinco oleadas.");
}

bool GameEngine::placePlant(PlantType type, int row, int column) {
    if (status_ != GameStatus::Running || row < 0 || row >= kRows || column < 0 || column >= kColumns) {
        emit(EventType::Error, "Coordenadas inválidas.", row, column);
        return false;
    }
    if (board_[row][column]) {
        emit(EventType::Error, "La casilla ya está ocupada.", row, column);
        return false;
    }
    const int cost = plantCost(type);
    if (sun_ < cost) {
        emit(EventType::Error, "No tienes soles suficientes.", row, column, cost);
        return false;
    }

    sun_ -= cost;
    if (type == PlantType::CherryBomb) {
        for (auto& zombie : zombies_) {
            if (std::abs(zombie.row - row) <= 1 && std::abs(zombie.column - column) <= 1) {
                zombie.health -= 1000;
                emit(EventType::PlantAttacked, "Cherry Bomb explotó.", zombie.row, zombie.column, 1000);
            }
        }
        emit(EventType::PlantPlaced, "Cherry Bomb colocada y detonada.", row, column);
        cleanUp();
        return true;
    }

    board_[row][column] = std::make_unique<Plant>(type);
    emit(EventType::PlantPlaced, "Planta colocada.", row, column, cost);
    return true;
}

bool GameEngine::removePlant(int row, int column) {
    if (row < 0 || row >= kRows || column < 0 || column >= kColumns || !board_[row][column]) {
        emit(EventType::Error, "No hay una planta en esa casilla.", row, column);
        return false;
    }
    board_[row][column].reset();
    emit(EventType::PlantRemoved, "Planta retirada.", row, column);
    return true;
}

void GameEngine::updatePlants() {
    bool globalFreeze = false;
    for (int r = 0; r < kRows; ++r) {
        for (int c = 0; c < kColumns; ++c) {
            Plant* plant = board_[r][c].get();
            if (!plant) continue;

            if (plant->type == PlantType::Sunflower && ++plant->cooldown >= 2) {
                plant->cooldown = 0;
                sun_ += 25;
                emit(EventType::SunCollected, "El girasol produjo 25 soles.", r, c, 25);
            } else if (plant->type == PlantType::DefensiveMushroom && plant->health < plant->maxHealth) {
                plant->health = std::min(plant->maxHealth, plant->health + 1);
            } else if (plant->type == PlantType::IcePlant && ++plant->cooldown >= 4) {
                plant->cooldown = 0;
                globalFreeze = true;
            }

            for (auto& zombie : zombies_) {
                if (zombie.health <= 0 || zombie.row != r || zombie.column < c) continue;
                if (plant->type == PlantType::Cactus) {
                    zombie.health -= 25;
                    emit(EventType::PlantAttacked, "Cactus lanzó un ataque.", r, zombie.column, 25);
                } else if (plant->type == PlantType::IcePlant) {
                    zombie.health -= 15;
                    zombie.slowed = true;
                    emit(EventType::PlantAttacked, "Planta de hielo ralentizó al zombi.", r, zombie.column, 15);
                }
            }
        }
    }
    if (globalFreeze) {
        for (auto& zombie : zombies_) if (zombie.type != ZombieType::Frozen) zombie.slowed = true;
        emit(EventType::Info, "Ventisca: los zombis han sido ralentizados.");
    }
}

void GameEngine::updateZombies() {
    for (auto& zombie : zombies_) {
        if (zombie.health <= 0) continue;
        Plant* target = zombie.column >= 0 && zombie.column < kColumns
            ? board_[zombie.row][zombie.column].get() : nullptr;

        if (target) {
            ++zombie.attackCounter;
            const int damage = zombie.type == ZombieType::Helmet ? 1000 :
                               zombie.type == ZombieType::Yeti ? (zombie.attackCounter % 3 == 0 ? 40 : 20) :
                               zombie.type == ZombieType::Frozen ? 15 : 10;
            target->health -= damage;
            damageReceived_ += damage;
            emit(EventType::ZombieAttacked, "Un zombi atacó una planta.", zombie.row, zombie.column, damage);
            if (zombie.type == ZombieType::PoleVault && zombie.hasPole) {
                zombie.hasPole = false;
                zombie.column = std::max(-1, zombie.column - 2);
            }
            continue;
        }

        if (zombie.type != ZombieType::Frozen && zombie.slowed) {
            zombie.slowed = false;
            continue;
        }
        int interval = zombie.type == ZombieType::Fast ? 1 :
                       zombie.type == ZombieType::Helmet ? 3 :
                       zombie.type == ZombieType::Yeti ? 3 : 2;
        if (++zombie.moveCounter >= interval) {
            zombie.moveCounter = 0;
            --zombie.column;
            emit(EventType::ZombieMoved, "Un zombi avanzó.", zombie.row, zombie.column);
        }
        if (zombie.column < 0) {
            status_ = GameStatus::Lost;
            emit(EventType::Defeat, "Los zombis llegaron a la casa. Fin de la partida.", zombie.row, zombie.column);
            return;
        }
    }
}

int GameEngine::waveSize() const noexcept { return 5 + wave_ * 2; }

void GameEngine::spawnZombie() {
    std::uniform_int_distribution<int> lane(0, kRows - 1);
    std::uniform_int_distribution<int> kind(0, 99);
    const int roll = kind(random_);
    ZombieType type = roll < 25 ? ZombieType::Fast :
                      roll < 50 ? ZombieType::Helmet :
                      roll < 75 ? ZombieType::PoleVault :
                      roll < 90 ? ZombieType::Frozen : ZombieType::Yeti;
    zombies_.emplace_back(type, lane(random_));
    ++spawnedThisWave_;
    emit(EventType::ZombieSpawned, "Un zombi apareció en el jardín.", zombies_.back().row, kColumns - 1,
         static_cast<int>(type));
}

void GameEngine::cleanUp() {
    for (auto& row : board_) {
        for (auto& plant : row) if (plant && plant->health <= 0) plant.reset();
    }
    const auto oldSize = zombies_.size();
    zombies_.erase(std::remove_if(zombies_.begin(), zombies_.end(), [this](const Zombie& z) {
        if (z.health <= 0) { ++killed_; emit(EventType::ZombieKilled, "Zombi eliminado.", z.row, z.column); return true; }
        return false;
    }), zombies_.end());
    (void)oldSize;
}

void GameEngine::completeWaveIfNeeded() {
    if (spawnedThisWave_ >= waveSize() && zombies_.empty()) {
        sun_ += 150;
        emit(EventType::WaveCompleted, "Oleada completada. Recompensa: 150 soles.", -1, -1, 150);
        if (wave_ >= kMaxWaves) {
            status_ = GameStatus::Won;
            emit(EventType::Victory, "¡Victoria! Has defendido tu casa.", -1, -1, wave_);
            return;
        }
        preparationTurns_ = 5;
        spawnedThisWave_ = 0;
        waveTurn_ = 0;
    }
}

void GameEngine::nextTurn() {
    if (status_ != GameStatus::Running) return;
    ++turn_;
    ++sunCounter_;
    if (sunCounter_ >= 5) {
        sun_ += 25;
        sunCounter_ = 0;
        emit(EventType::SunCollected, "Cayeron 25 soles del cielo.", -1, -1, 25);
    }

    updatePlants();
    cleanUp();
    updateZombies();
    cleanUp();
    if (status_ != GameStatus::Running) return;

    if (preparationTurns_ > 0) {
        --preparationTurns_;
        if (preparationTurns_ == 0) {
            ++wave_;
            waveTurn_ = 0;
            spawnedThisWave_ = 0;
            emit(EventType::WaveStarted, "Comienza la oleada " + std::to_string(wave_) + ".", -1, -1, wave_);
        }
        return;
    }

    ++waveTurn_;
    if (spawnedThisWave_ < waveSize() && waveTurn_ % 2 == 0) spawnZombie();
    completeWaveIfNeeded();
}

GameSnapshot GameEngine::snapshot() const {
    GameSnapshot result;
    result.status = status_;
    result.sun = sun_;
    result.wave = wave_;
    result.turn = turn_;
    result.points = wave_ * 100 + killed_ * 10 - damageReceived_ / 2;
    result.zombiesKilled = killed_;
    result.damageReceived = damageReceived_;
    result.zombiesRemainingToSpawn = std::max(0, waveSize() - spawnedThisWave_);
    for (int r = 0; r < kRows; ++r) {
        for (int c = 0; c < kColumns; ++c) {
            const Plant* plant = board_[r][c].get();
            if (!plant) continue;
            result.occupied[r][c] = true;
            result.plants[r][c] = {plant->type, plant->health, plant->maxHealth};
        }
    }
    for (const auto& zombie : zombies_) {
        result.zombies.push_back({zombie.type, zombie.row, zombie.column, zombie.health,
                                  zombie.maxHealth, zombie.slowed, zombie.hasPole});
    }
    return result;
}

std::vector<GameEvent> GameEngine::consumeEvents() {
    std::vector<GameEvent> result;
    result.swap(events_);
    return result;
}

GameStatus GameEngine::status() const noexcept { return status_; }

} // namespace pvz
