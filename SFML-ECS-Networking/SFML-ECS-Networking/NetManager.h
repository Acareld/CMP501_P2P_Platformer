#pragma once
#include "SFML/Network.hpp"
#include "SFML/Graphics.hpp"
#include "PlayerMsg.h"
#include <deque>
#include "../MatchmakingServer/MMMessage.h"

class NetManager
{
public:
	NetManager();
	bool listen(unsigned short port);
	unsigned short getListenPort();
	bool accept();
	bool connect(sf::IpAddress ip, unsigned short port);
	bool send(sf::Packet packet);
	bool flushOne();
	MMMessage mmHandshake(sf::TcpSocket& mm, unsigned short port);

	std::optional<sf::Packet> receive();
	void setNonBlocking();
	sf::Vector2f interpolate(float dt);
	void pushQueue(sf::Packet&& packet)
	{
		sendQueue.emplace_back(std::move(packet));
	}
	void popQueue()
	{
		sendQueue.pop_front();
	}
	std::deque<PlayerMsg> posMessageHistory;

private:
	sf::TcpSocket peerSock;
	sf::TcpListener listener;

	std::deque<sf::Packet> sendQueue;

	float inter_t = 0.f;

	
};