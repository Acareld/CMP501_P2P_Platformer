#pragma once
#include <cstdint>
#include "SFML/Network.hpp"

enum MsgType : std::uint8_t {
	NONE,
	PING,
	GAME_START,
	POSITION,
	OWNERSHIP, 
	ACTION
};

inline sf::Packet& operator<<(sf::Packet& p, MsgType t)
{
	return p << static_cast<std::uint8_t>(t);
}

inline sf::Packet& operator>>(sf::Packet& p, MsgType& t)
{
	std::uint8_t raw;
	p >> raw;
	t = static_cast<MsgType>(raw);
	return p;
}

struct PlayerMsg {
	MsgType id = NONE;

	float time = 0.f;
	//position
	float x = 0.f;
	float y = 0.f;
	bool facingRight = false;
	bool isOwner = false; // flag if ball is picked up or dropped
	//action
	float vecX = 0.f;
	float vecY = 0.f;
};

