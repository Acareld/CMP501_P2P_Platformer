#pragma once

#include <SFML/Graphics.hpp>

class Platform;

class Throwable {
public:
	enum State {Idle, Held, Thrown, HeldOther};

	Throwable(sf::Vector2f startPos);
	void InitPlatforms(const std::vector<Platform>& platforms);

	void Update(float dt);
	void Render(sf::RenderWindow& window);
	bool isOwner(int ownerId);
	const bool CanPickup() { return state == State::Idle; };
	void HoldAt(sf::Vector2f handPos);
	void PickUp(int ownerId);
	void Drop();
	void ThrowWith(sf::Vector2f v0, sf::Vector2f startPos);

	bool CollidePlatform(const Platform& plat);
	void CheckPlatformCollision();

	const State GetState() { return state; }
	const sf::Vector2f GetPosition() { return pos; }

private:
	sf::CircleShape sprite;

	sf::Vector2f pos;
	sf::Vector2f vel;
	bool onGround = false;
	State state = State::Idle;
	std::optional<int> owner;
	float regrabCD = 0.f;

	float radius = 10.f;

	sf::Vector2f lastSafePosition = { 0.f, 0.f };

	std::vector<Platform> platforms;

	float acc = 0.f;

	float gravity = 960.f;

	float throwPower = 550.f;
};