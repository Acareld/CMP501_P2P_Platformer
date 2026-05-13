#pragma once
#include <SFML\Graphics.hpp>
#include <vector>
#include <iostream>
#include "platform.h"

using namespace sf;

class Player {
public: 
	Player(int team, std::shared_ptr<Texture> texture, Vector2f startPos);
	void Render(RenderWindow &window);
	void Update(float dt);
	void InitPlatforms(const std::vector<Platform>& platforms);
	void Collide();
	bool CollidePlatform(const Platform& plat);
	void CheckPlatformCollision();
	void UpdatePos(Vector2f pos, bool facingRight);
	const Vector2f GetHand() { return position + Vector2f((facing.right ? 12.f : -12.f), 8.f); }

	Vector2f position = { 0.f, 0.f };
	float mSpeed = 150.0f;

	float jumpCounter = 0;
	
	float xvel = 0;
	float yvel = 0;

	sf::Vector2i PosToInteger(sf::Vector2f p)
	{
		return { (int)std::lround(p.x), (int)std::lround(p.y) };
	}

	bool HasNetPosChanged()
	{
		sf::Vector2i q = PosToInteger(position);
		bool facingRight = facing.right;

		if (q != lastSentPos)
		{
			lastSentPos = q;
			return true;
		}
		return false;
	}

	struct {
		bool left = false;
		bool right = false;
	} facing;

	struct {
		bool left = false;
		bool right = false;
		bool jump = false;
		bool down = false;
		bool sprinting = false;
	} isMoving;
	bool onGround = false;
	bool holdsBall = false;

	int GetTeam() { return team; }
private:
	int team = -1;
	std::shared_ptr<Texture> playerTexture;
	sf::Texture placeholder = sf::Texture(sf::Vector2u(1, 1));
	std::unique_ptr<Sprite> playerSprite;
	
	std::vector<Platform> platforms;

	Vector2f lastSafePosition = { 0.f, 0.f };

	float scale = 0.02f;

	Vector2i lastSentPos = { INT_MIN, INT_MIN};
};