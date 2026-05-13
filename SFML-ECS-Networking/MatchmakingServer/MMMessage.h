#pragma once

#include <cstdint>
#include "SFML/Network.hpp"

enum MMMsgType : std::uint8_t {
	RegisterListenPort,
	MatchFound,
	Error
};

enum Role : std::uint8_t {
	Connect,
	Listen
};

struct MMMessage {
	MMMsgType type{};
	std::uint32_t ip;
	std::uint16_t port;	
	Role role = Role::Listen;
};

inline sf::Packet& operator<<(sf::Packet& p, const MMMsgType& t)
{
	return p << static_cast<std::uint8_t>(t);
}

inline sf::Packet& operator>>(sf::Packet& p, MMMsgType& t)
{
	std::uint8_t raw;
	p >> raw;
	t = static_cast<MMMsgType>(raw);
	return p;
}

inline sf::Packet& operator<<(sf::Packet& p, const Role& t)
{
	return p << static_cast<std::uint8_t>(t);
}

inline sf::Packet& operator>>(sf::Packet& p, Role& t)
{
	std::uint8_t raw;
	p >> raw;
	t = static_cast<Role>(raw);
	return p;
}

inline sf::Packet& operator<<(sf::Packet& p, const MMMessage& m)
{
	return p << m.type << m.ip << m.port << m.role;
}

inline sf::Packet& operator>>(sf::Packet& p, MMMessage& m)
{
	return p >> m.type >> m.ip >> m.port >> m.role;
}