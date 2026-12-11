#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace pvz {

constexpr int kRows = 5;
constexpr int kColumns = 9;
constexpr int kMaxWaves = 5;

enum class PlantType : int { Sunflower = 0, DefensiveMushroom = 1, Cactus = 2, IcePlant = 3, CherryBomb = 4 };
enum class ZombieType : int { Fast = 0, Helmet = 1, PoleVault = 2, Frozen = 3, Yeti = 4 };
enum class GameStatus : int { Ready = 0, Running = 1, Won = 2, Lost = 3 };
enum class EventType : int { Info = 0, SunCollected, PlantPlaced, PlantRemoved, PlantAttacked, ZombieSpawned, ZombieMoved, ZombieAttacked, ZombieKilled, WaveStarted, WaveCompleted, Victory, Defeat, Error };

struct GameEvent {
    EventType type = EventType::Info;
    std::string message;
    int row = -1;
    int column = -1;
    int value = 0;
};

struct PlantState {
    PlantType type = PlantType::Sunflower;
    int health = 0;
    int maxHealth = 0;
};

struct ZombieState {
    ZombieType type = ZombieType::Fast;
    int row = 0;
    int column = 8;
    int health = 0;
    int maxHealth = 0;
    bool slowed = false;
    bool hasPole = false;
};

struct GameSnapshot {
    GameStatus status = GameStatus::Ready;
    int sun = 50;
    int wave = 0;
    int turn = 0;
    int points = 0;
    int zombiesKilled = 0;
    int damageReceived = 0;
    int zombiesRemainingToSpawn = 0;
    std::array<std::array<bool, kColumns>, kRows> occupied{};
    std::array<std::array<PlantState, kColumns>, kRows> plants{};
    std::vector<ZombieState> zombies;
};

class GameEngine {
public:
    explicit GameEngine(std::uint32_t seed = std::random_device{}());
    ~GameEngine();
    GameEngine(GameEngine&&) noexcept;
    GameEngine& operator=(GameEngine&&) noexcept;
    GameEngine(const GameEngine&) = delete;
    GameEngine& operator=(const GameEngine&) = delete;

    void startNewGame();
    bool placePlant(PlantType type, int row, int column);
    bool removePlant(int row, int column);
    void nextTurn();
    GameSnapshot snapshot() const;
    std::vector<GameEvent> consumeEvents();
    GameStatus status() const noexcept;

    static int plantCost(PlantType type) noexcept;
    static int plantMaxHealth(PlantType type) noexcept;

private:
    struct Plant;
    struct Zombie;
    using PlantCell = std::unique_ptr<Plant>;

    std::array<std::array<PlantCell, kColumns>, kRows> board_{};
    std::vector<Zombie> zombies_;
    std::mt19937 random_;
    std::vector<GameEvent> events_;
    GameStatus status_ = GameStatus::Ready;
    int sun_ = 50;
    int wave_ = 0;
    int turn_ = 0;
    int waveTurn_ = 0;
    int spawnedThisWave_ = 0;
    int killed_ = 0;
    int damageReceived_ = 0;
    int sunCounter_ = 0;
    int preparationTurns_ = 5;

    void emit(EventType type, const std::string& message, int row = -1, int column = -1, int value = 0);
    void spawnZombie();
    void updatePlants();
    void updateZombies();
    void cleanUp();
    void completeWaveIfNeeded();
    int waveSize() const noexcept;
};

} // namespace pvz
