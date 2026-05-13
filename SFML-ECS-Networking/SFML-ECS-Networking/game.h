#pragma once
#include "player.h"
#include "Throwable.h"
#include "PlayerMsg.h"
#include "NetManager.h"

class Game
{
public:
	Game();

	void Render(sf::RenderWindow &window);
	void HandleEvents(const std::optional<sf::Event> event, RenderWindow &window);
	void Update(float dt, float game_t);
	bool AddPlayer(int team, Vector2f position);
	void InitPlatforms();
	void InitNetworking(std::unique_ptr<NetManager> netManager);
	void DrawPlatforms(RenderWindow& window);
	void LoadTextures();
	void BallPickup();
	void BallThrow(RenderWindow &window);
	PlayerMsg GetNetUpdate();
	void HandleNetUpdate(PlayerMsg msg);
	void SendPositionNetUpdate();
	void SendPickupNetUpdate();
	void SendDropNetUpdate();
	void SendThrowNetUpdate(Vector2f throwVec);

private:
	std::vector<std::unique_ptr<Player>> players;
	std::vector<Platform> platforms;

	sf::Texture backgroundTexture;
	sf::Texture placeholder = sf::Texture(sf::Vector2u(1, 1));
	
	std::unordered_map<int, std::shared_ptr<Texture>> playerTextures;

	sf::Sprite background = sf::Sprite(placeholder);

	std::unique_ptr<Throwable> ball;

	std::unique_ptr<NetManager> netMgr;

	float game_time;
	float pickupTime = -1.f;
	float send_timer = 0.f;
	float send_rate = 0.1f; // 10Hz
	

	//std::optional<sf::Sprite> background;
};
