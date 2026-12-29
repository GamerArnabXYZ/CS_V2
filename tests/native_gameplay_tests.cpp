#include <cmath>
#include <cstdlib>
#include <iostream>

#include "engine/game/Player.hpp"
#include "engine/game/World.hpp"
#include "engine/input/InputManager.hpp"

namespace {
int checks = 0;
int failures = 0;

void check(bool condition, const char* description) {
    ++checks;
    if (condition) {
        std::cout << "[PASS] " << description << '\n';
    } else {
        ++failures;
        std::cerr << "[FAIL] " << description << '\n';
    }
}

bool near(float a, float b, float epsilon = 0.001f) {
    return std::fabs(a - b) <= epsilon;
}

int activeParticles(const World& world) {
    int count = 0;
    for (const Particle& particle : world.particles) {
        if (particle.active) ++count;
    }
    return count;
}

void testPlayerMovement() {
    Player player;

    player.update(0.1f, Action::LEFT);
    check(player.targetLane == 0, "Player switches from center to left lane");
    check(player.pos.x < 0.0f, "Player begins interpolating toward left lane");

    player.update(0.1f, Action::LEFT);
    check(player.targetLane == 0, "Player cannot move beyond the left lane");

    player.update(0.1f, Action::RIGHT);
    check(player.targetLane == 1, "Player switches back to center lane");
    check(player.pos.x > -2.0f, "Lane interpolation moves toward the new target");
}

void testJumpAndSlide() {
    Player player;
    player.update(0.05f, Action::JUMP);
    check(player.isJumping, "Jump action starts a jump");
    check(player.pos.y > 0.5f, "Jump raises the player above ground");

    for (int i = 0; i < 100 && player.isJumping; ++i) {
        player.update(0.02f, Action::NONE);
    }
    check(!player.isJumping, "Player lands and exits the jumping state");
    check(near(player.pos.y, 0.5f), "Landing restores the ground height");

    player.update(0.01f, Action::SLIDE);
    check(player.isSliding, "Slide action starts a slide");
    check(player.slideTimer > 0.0f && player.slideTimer < 0.75f,
          "Slide timer begins counting down immediately");

    for (int i = 0; i < 40 && player.isSliding; ++i) {
        player.update(0.02f, Action::NONE);
    }
    check(!player.isSliding, "Slide ends after its duration");
}

void testSneakAbility() {
    Player player;
    const float initialSpeed = player.speed;
    player.update(0.1f, Action::SNEAK);

    check(player.isSneaking, "Sneak action activates the ability");
    check(near(player.sneakTimer, Player::SNEAK_ACTIVE_DURATION - 0.1f),
          "Sneak active timer starts at five seconds");
    check(near(player.movementSpeed(), player.speed * 0.5f),
          "Sneak halves effective world movement speed");
    check(near(-player.pos.z, player.movementSpeed() * 0.1f),
          "Sneak movement uses the reduced speed");

    for (int i = 0; i < 60 && player.isSneaking; ++i)
        player.update(0.1f, Action::NONE);
    check(!player.isSneaking, "Sneak automatically ends after its active duration");
    check(near(player.sneakCooldownTimer, Player::SNEAK_COOLDOWN_DURATION),
          "Sneak starts a 25-second cooldown after ending");

    player.update(1.0f, Action::SNEAK);
    check(!player.isSneaking, "Sneak cannot reactivate during cooldown");
    check(near(player.sneakCooldownTimer, 24.0f),
          "Cooldown counts down in real time");

    player.update(24.0f, Action::NONE);
    check(player.canActivateSneak(), "Sneak becomes available after cooldown");
    player.update(0.01f, Action::SNEAK);
    check(player.isSneaking, "Sneak can activate again after cooldown");
    check(player.speed > initialSpeed, "Normal speed progression remains intact");
}

void testComboAndSpeed() {
    Player player;
    player.addCombo();
    player.addCombo();
    check(player.combo == 2, "Combo increments for consecutive collectibles");
    check(near(player.comboTimer, Player::COMBO_WINDOW),
          "Adding a combo refreshes its timer");

    player.update(Player::COMBO_WINDOW + 0.1f, Action::NONE);
    check(player.combo == 0, "Combo resets after its timer expires");

    Player fastPlayer;
    fastPlayer.update(100.0f, Action::NONE);
    check(near(fastPlayer.speed, Player::MAX_SPEED),
          "Player speed never exceeds MAX_SPEED");
}

void testInputManager() {
    InputManager& input = InputManager::instance();
    input.popAction();

    input.handleSwipe(0.0f, 0.0f);
    check(input.popAction() == Action::JUMP, "Tap maps to jump");

    input.handleSwipe(80.0f, 0.0f);
    check(input.popAction() == Action::RIGHT, "Right swipe maps to right lane");

    input.handleSwipe(-80.0f, 0.0f);
    check(input.popAction() == Action::LEFT, "Left swipe maps to left lane");

    input.handleSwipe(0.0f, -80.0f);
    check(input.popAction() == Action::SLIDE, "Downward-coordinate swipe maps to slide");

    input.pushAction(Action::LEFT);
    input.handleSwipe(80.0f, 0.0f);
    check(input.popAction() == Action::RIGHT,
          "A newer gesture replaces an unconsumed action");
}

void testWorldProgressionAndParticles() {
    std::srand(1234);
    World world;
    const std::size_t initialObjects = world.objects.size();

    check(initialObjects >= 8, "World constructor creates initial obstacle and coin rows");
    check(world.biomeForDistance(400) == Biome::PLAINS,
          "Plains biome includes the 400-distance boundary");
    check(world.biomeForDistance(401) == Biome::DESERT,
          "Desert biome begins after 400 distance");
    check(world.biomeForDistance(1001) == Biome::SNOWY,
          "Snowy biome begins after 1000 distance");
    check(world.biomeForDistance(2001) == Biome::NETHER,
          "Nether biome begins after 2000 distance");

    world.update(-401.0f, 0.016f);
    check(world.distanceTravelled == 401, "World tracks distance from player position");
    check(world.currentBiome == Biome::DESERT, "World updates the active biome");
    check(world.objects.size() > initialObjects, "World spawns rows as the player advances");

    world.spawnCollectParticles(Vec3(0.0f, 1.0f, -5.0f), Vec3(0.1f, 0.9f, 0.4f));
    check(activeParticles(world) == 8, "Collectible effect creates eight active particles");

    world.update(-401.0f, 2.0f);
    check(activeParticles(world) == 0, "Expired particles become inactive");

    const std::size_t deathParticleStart = world.particles.size();
    world.spawnDeathParticles(Vec3(0.0f, 1.0f, -5.0f));
    const float startY = world.particles[deathParticleStart].pos.y;
    world.updateParticles(0.1f);
    check(world.particles[deathParticleStart].pos.y > startY,
          "Particle effects continue moving when updated independently of world spawning");
    world.updateParticles(2.0f);
    check(activeParticles(world) == 0,
          "Death particles expire when the game-over state continues updating effects");
}
} // namespace

int main() {
    testPlayerMovement();
    testJumpAndSlide();
    testSneakAbility();
    testComboAndSpeed();
    testInputManager();
    testWorldProgressionAndParticles();

    std::cout << "\n" << checks << " checks, " << failures << " failures\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
