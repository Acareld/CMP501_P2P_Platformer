#include "game.h"

using namespace sf;

const float MAX_HISTORY = 3.f;

Game::Game()
{
	LoadTextures();
	if (!backgroundTexture.loadFromFile("Assets/background.png"))
	{
		backgroundTexture = placeholder;
	}
	backgroundTexture.setRepeated(true);
	background.setTexture(backgroundTexture);
	background.setTextureRect(IntRect({ 0,0 }, { 1280, 720 }));
	InitPlatforms();
	ball = std::make_unique<Throwable>(Throwable({ 70.f, 680.f }));
	ball->InitPlatforms(platforms);
}

void Game::LoadTextures()
{
	playerTextures[0] = std::make_shared<Texture>("Assets/fireball.png");
	playerTextures[1] = std::make_shared<Texture>("Assets/fireball_1.png");
}

void Game::HandleEvents(const std::optional<Event> event, RenderWindow &window) 
{
	if (const auto* keyPressed = event->getIf<Event::KeyPressed>())
	{
		if (keyPressed->scancode == Keyboard::Scancode::A)
		{
			players.at(0)->isMoving.left = true;
			players.at(0)->isMoving.right = false;
		}
		else if (keyPressed->scancode == Keyboard::Scancode::D)
		{
			players.at(0)->isMoving.left = false;
			players.at(0)->isMoving.right = true;
		}
		else if (keyPressed->scancode == Keyboard::Scancode::W)
		{
			players.at(0)->isMoving.jump = true;
		}
		else if (keyPressed->scancode == Keyboard::Scancode::E)
		{
			BallPickup();
		}
		else if (keyPressed->scancode == Keyboard::Scancode::F)
		{
			BallThrow(window);
		}
		
		//sprinting 
		else if (keyPressed->scancode == Keyboard::Scancode::LShift)
		{
			players.at(0)->isMoving.sprinting = true;
		}
		
	}


	if (const auto* keyReleased = event->getIf<Event::KeyReleased>())
	{
		if (keyReleased->scancode == Keyboard::Scancode::A)
		{
			players.at(0)->isMoving.left = false;
		}
		else if (keyReleased->scancode == Keyboard::Scancode::D)
		{
			players.at(0)->isMoving.right = false;
		}
		if (keyReleased->scancode == Keyboard::Scancode::W)
		{
			players.at(0)->isMoving.jump = false;
		}
		if (keyReleased->scancode == Keyboard::Scancode::LShift)
		{
			players.at(0)->isMoving.sprinting = false;
		}
	}
}


void Game::Update(float dt, float game_t) 
{
	game_time = game_t;
	players.at(0)->Update(dt);
	Vector2f interPos = { 0.f, 0.f };
	send_timer += dt;
	
	if (send_timer >= send_rate) 
	{	
		if (players.at(0)->HasNetPosChanged())
		{
			SendPositionNetUpdate();
		}
		netMgr->flushOne();
		send_timer = 0;
	}
	PlayerMsg msg = GetNetUpdate();
	HandleNetUpdate(msg);


	if (ball->GetState() == Throwable::State::Held)
	{
		Vector2f hand = { 0.f, 0.f };
		if (ball->isOwner(players.at(0)->GetTeam()))
		{
			hand = players.at(0)->GetHand();
		}
		else // when state == held, there must be an owner
		{
			hand = players.at(1)->GetHand();
		}
		
		ball->HoldAt(hand);
	}

	if (!netMgr->posMessageHistory.empty())
	{
		interPos = netMgr->interpolate(dt);
		bool facingRight = msg.facingRight;
		if (msg.id != MsgType::POSITION)
		{
			facingRight = players.at(1)->facing.right;
		}
		players.at(1)->UpdatePos(interPos, facingRight);
	}
	
	ball->Update(dt);
}




void Game::Render(sf::RenderWindow& window) 
{
	window.draw(background);
	DrawPlatforms(window);
	for (int i = 0; i < players.size(); i++) {
		players.at(i)->Render(window);
	}
	ball->Render(window);
}

bool Game::AddPlayer(int team, Vector2f position)
{
	std::unique_ptr<Player> player = std::make_unique<Player>(Player(team, playerTextures[team], position));
	player->InitPlatforms(platforms);

	players.emplace_back(std::move(player));
	return true;
}

void Game::BallPickup()
{
	const float pickUpDist = 30.f;
	Vector2f hand = players.at(0)->GetHand();
	if (ball->GetState() == Throwable::State::Held)
	{
		ball->Drop();
		players.at(0)->holdsBall = false;
		SendDropNetUpdate();
	}
	else if (
		(ball->GetPosition() - hand).x * (ball->GetPosition() - hand).x +
		(ball->GetPosition() - hand).y * (ball->GetPosition() - hand).y <= pickUpDist * pickUpDist)
	{
		ball->PickUp(players.at(0)->GetTeam());
		players.at(0)->holdsBall = true;
		SendPickupNetUpdate();
	}
}

void Game::BallThrow(RenderWindow &window)
{
	if (ball->GetState() == Throwable::State::Held)
	{
		Vector2i mousePixelPos = sf::Mouse::getPosition(window);
		Vector2f mouseWorldPos = window.mapPixelToCoords(mousePixelPos);
		Vector2f d = mouseWorldPos - players.at(0)->GetHand();

		float len = std::sqrt(d.x * d.x + d.y * d.y);
		Vector2f dir = { 0.f,0.f };
		if (len != 0) {
			dir = { d.x / len, d.y / len };
		}
		 // throw power added in throwable.cpp
		Vector2f hand = players.at(0)->GetHand();
		ball->ThrowWith(dir, hand);
		players.at(0)->holdsBall = false;

		SendThrowNetUpdate(dir);
	}
}

PlayerMsg Game::GetNetUpdate()
{
	PlayerMsg msg;
	std::optional<Packet> packetOpt = netMgr->receive();
	if (packetOpt.has_value())
	{
		Packet packet = packetOpt.value();
		packet >> msg.id;
		std::string history_msg = "Current queue: \n";
		switch (msg.id)
		{
		case POSITION:
			packet >> msg.time >> msg.x >> msg.y >> msg.facingRight;
			break;
		case OWNERSHIP:
			packet >> msg.time >> msg.isOwner;
			break;
		case ACTION:
			packet >> msg.time >> msg.vecX >> msg.vecY;
			break;
		}
	}
	else {
		// no packet to receive, continue
	}
	return msg;
}

void Game::HandleNetUpdate(PlayerMsg msg)
{
	switch (msg.id)
	{
	case NONE:
		break;
	case POSITION:
		netMgr->posMessageHistory.push_front(msg);
		if (netMgr->posMessageHistory.size() > MAX_HISTORY)
		{
			netMgr->posMessageHistory.pop_back();
		}
		break;
	case OWNERSHIP:

		if (msg.isOwner)
		{
			if (ball->isOwner(players.at(0)->GetTeam()))
			{
				if (pickupTime != -1.f && msg.time < pickupTime)
				{
					ball->Drop();
					pickupTime = -1.f;
				}
				else
				{
					return;
				}
			}

			ball->PickUp(players.at(1)->GetTeam());
			ball->HoldAt(players.at(1)->GetHand());
		}
		else {
			ball->Drop();
		}
		break;
	case ACTION:
		ball->ThrowWith({ msg.vecX, msg.vecY }, players.at(1)->GetHand()); 
		break;
	}
}

void Game::SendPositionNetUpdate()
{
	Vector2f pos = players.at(0)->position;
	bool right = players.at(0)->facing.right;
	PlayerMsg msg;
	msg.id = MsgType::POSITION;
	msg.time = game_time;
	msg.x = pos.x;
	msg.y = pos.y;
	msg.facingRight = right;
	Packet packet;
	packet << msg.id << msg.time << msg.x << msg.y << msg.facingRight;
	netMgr->pushQueue(std::move(packet));
}

void Game::SendPickupNetUpdate()
{
	PlayerMsg msg;
	msg.id = MsgType::OWNERSHIP;
	msg.time = game_time;
	msg.isOwner = true;
	pickupTime = msg.time;
	Packet packet;
	packet << msg.id << msg.time << msg.isOwner;
	netMgr->pushQueue(std::move(packet));
}

void Game::SendDropNetUpdate()
{
	PlayerMsg msg;
	msg.id = MsgType::OWNERSHIP;
	msg.time = game_time;
	msg.isOwner = false;
	pickupTime = -1.f;
	Packet packet;
	packet << msg.id << msg.time << msg.isOwner;
	netMgr->pushQueue(std::move(packet));
}

void Game::SendThrowNetUpdate(Vector2f throwVec)
{
	PlayerMsg msg;
	msg.id = ACTION;
	msg.time = game_time;
	msg.vecX = throwVec.x;
	msg.vecY = throwVec.y;
	pickupTime = -1.f;
	Packet packet;
	packet << msg.id << msg.time << msg.vecX << msg.vecY; 
	netMgr->pushQueue(std::move(packet));

}


void Game::InitPlatforms()
{
	//ground platform
	platforms.emplace_back( 0.f,700.f, 250.f,20.f,Color(83, 46, 17, 255), PlatType::GROUND);
	platforms.emplace_back(350.f, 700.f, 100.f, 20.f, Color(83, 46, 17, 255), PlatType::GROUND);
	platforms.emplace_back(550.f, 700.f, 80.f, 20.f, Color(83, 46, 17, 255), PlatType::GROUND);
	platforms.emplace_back(630.f, 700.f, 250.f, 20.f, Color::Black, PlatType::DEATH);
	platforms.emplace_back(880.f, 700.f, 400.f, 20.f, Color(83, 46, 17, 255), PlatType::GROUND);
	//left side border
	platforms.emplace_back(0.f, 0.f, 20.f, 720.f, Color(83, 46, 17, 255), PlatType::GROUND);
	//right side border
	platforms.emplace_back(1260.f, 0.f, 20.f, 720.f, Color(83, 46, 17, 255), PlatType::GROUND);
	//top border
	platforms.emplace_back(0.f, 0.f, 1280.f, 20.f, Color(83, 46, 17, 255), PlatType::GROUND);

	//first ceiling
	platforms.emplace_back(0.f, 600.f, 500.f, 20.f, Color::Green, PlatType::GROUND);
	platforms.emplace_back(600.f, 600.f, 300.f, 20.f, Color::Green, PlatType::GROUND);
	platforms.emplace_back(500.f, 600.f, 100.f, 20.f, Color(255, 255, 255, 120), PlatType::BALL_COLLIDE_ONLY);
	platforms.emplace_back(480.f, 500.f, 20.f, 100.f, Color::Green, PlatType::GROUND);
	platforms.emplace_back(500.f, 500.f, 450.f, 20.f, Color::Green, PlatType::GROUND);
	platforms.emplace_back(950.f, 500.f, 20.f, 100.f, Color::Green, PlatType::GROUND);
	platforms.emplace_back(900.f, 600.f, 50.f, 20.f, Color(255, 255, 255, 120), PlatType::BALL_COLLIDE_ONLY);
	platforms.emplace_back(950.f, 600.f, 230.f, 20.f, Color::Green, PlatType::GROUND);

	platforms.emplace_back(250.f, 700.f, 100.f, 20.f, Color::Red, PlatType::FIRE);
	platforms.emplace_back(450.f, 700.f, 100.f, 20.f, Color::Blue, PlatType::WATER);
}

void Game::InitNetworking(std::unique_ptr<NetManager> netManager)
{
	netMgr = std::move(netManager);
}

void Game::DrawPlatforms(RenderWindow& window)
{
	for (int i = 0; i < platforms.size(); i++) {
		platforms.at(i).draw(window);
	}
}