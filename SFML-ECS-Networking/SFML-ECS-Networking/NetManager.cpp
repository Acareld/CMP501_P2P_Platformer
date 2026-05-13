#include "NetManager.h"
#include <iostream>
#include "utils.h"

using namespace sf;

NetManager::NetManager()
{

}

bool NetManager::listen(unsigned short port)
{
	if (listener.listen(port) != Socket::Status::Done)
	{
		return false;
	}
	return true;
}

unsigned short NetManager::getListenPort()
{
	return listener.getLocalPort();
}


bool NetManager::accept()
{
	bool valid = false;
	if (listener.accept(peerSock) == Socket::Status::Done)
	{
		valid = true;
	}
	return valid;
}

bool NetManager::connect(IpAddress ip, unsigned short port)
{
	bool valid = false;
	if (peerSock.connect(ip, port) == Socket::Status::Done)
	{
		valid = true;
	}
	return valid;
}

bool NetManager::send(Packet packet)
{
	Socket::Status status = peerSock.send(packet);
	if (status == Socket::Status::Done)
	{
		return true;
	}
	else // error / disconnected
	{
		std::cout << "Error while sending netmgr" << std::endl;
		return false;
	}
}

bool NetManager::flushOne()
{
	if (sendQueue.empty()) return true;
	
	Socket::Status status = peerSock.send(sendQueue.front());
	if (status == Socket::Status::Done)
	{
		popQueue();
		return true;
	}
	else if (status == Socket::Status::Partial || status == Socket::Status::NotReady)
	{
		return true;
	}
	else 
	{
		std::cout << "Error while sending netmgr" << std::endl;
		return false;
	}
}

MMMessage NetManager::mmHandshake(TcpSocket& mm, unsigned short port)
{
	mm.setBlocking(true);

	sf::Clock timer;
	const float timeoutSec = 30.f;

	while (true)
	{
		Socket::Status status = mm.connect(sf::IpAddress::LocalHost, 45000);

		if (status == sf::Socket::Status::Done)
			break;

		sf::sleep(sf::milliseconds(250));

		if (timer.getElapsedTime().asSeconds() > timeoutSec)
		{
			Utils::printMsg("MM connect timed out", MessageType::error);
			return MMMessage{MMMsgType::Error};
		}
	}

	sf::Packet p;
	MMMessage reg{ MMMsgType::RegisterListenPort, 0, port, Role::Listen };
	p << reg;
	Socket::Status st = mm.send(p);
	if (st != sf::Socket::Status::Done)
	{
		Utils::printMsg("mm send registerListenPort failed", MessageType::error);
	}

	sf::Packet resp;
	Socket::Status rs = mm.receive(resp);

	if (rs != sf::Socket::Status::Done)
	{
		Utils::printMsg("mm receive match found failed", MessageType::error);
	}

	MMMessage match{};
	if (!(resp >> match))
	{
		Utils::printMsg("mm match found parse failed", MessageType::error);
	}

	if (match.type != MMMsgType::MatchFound)
	{
		Utils::printMsg("unexpected mm message type", MessageType::error);
	}

	return match;
}

std::optional<Packet> NetManager::receive()
{
	Packet packet;
	Socket::Status status = peerSock.receive(packet);
	if (status == Socket::Status::Error)
	{
		std::cout << "Error while receiving" << std::endl;
		return std::nullopt;
	}
	else if (status == Socket::Status::NotReady)
	{
		return std::nullopt;
	}
	else //status done
	{
		inter_t = 0.f;
		return packet;
	}
	
}

Vector2f NetManager::interpolate(float dt)
{
	float step = 0.f;

	if (posMessageHistory.size() > 1) 
		step = 1.f / ((posMessageHistory[0].time - posMessageHistory[1].time) / dt);
	else
		step = 0.f;

	// Add step to inter_t
	inter_t += step;

	// Clamp inter_t to max of 1.f
	if (inter_t > 1.f)
		inter_t = 1.f;
	Vector2f pos0 = { posMessageHistory[0].x, posMessageHistory[0].y };
	if (posMessageHistory.size() > 1) { // Make sure we have at least 2 messages for Linear interpolation.
		// Calculate new position by interpolating between last two known positons.
		Vector2f pos1 = { posMessageHistory[1].x, posMessageHistory[1].y };
		
		return (1 - inter_t) * pos1 + inter_t * pos0;
	}
	else
		return pos0; // Just return the last known position.

}

void NetManager::setNonBlocking()
{
	peerSock.setBlocking(false);
}