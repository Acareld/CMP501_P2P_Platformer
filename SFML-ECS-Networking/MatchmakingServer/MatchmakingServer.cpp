// MatchmakingServer.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <SFML\Graphics.hpp>
#include <SFML\Network.hpp>
#include <sstream>
#include <iomanip>
#include <iostream>
#include "MMMessage.h"
#include "../SFML-ECS-Networking/utils.h"
#include <deque>

using namespace sf;

const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720; 

static constexpr unsigned short MM_PORT = 45000;

struct Player
{
    sf::TcpSocket socket;
    std::optional<std::uint32_t> ip;
    std::optional<unsigned short> listenPort; 
    bool ready = false;

    std::deque<Packet> outbox;
};

// queue message to be sent
static void queueMM(Player& p, MMMessage msg)
{
    sf::Packet packet;
    packet << msg;
    p.outbox.emplace_back(std::move(packet));
}

// send front message in queue
static bool trySendOne(Player& p)
{
    if (p.outbox.empty())
        return true;

    sf::Socket::Status s = p.socket.send(p.outbox.front());

    if (s == sf::Socket::Status::Done)
    {
        p.outbox.pop_front();
        return true;
    }

    if (s == sf::Socket::Status::NotReady || s == sf::Socket::Status::Partial)
    {
        return true;
    }
    return false;
}
int main()
{
    bool matchQueued = false;

    Utils::printMsg("MMServer startup");

    sf::RenderWindow window(sf::VideoMode({ 800, 600 }), "Matchmaking Server");
    window.setFramerateLimit(60);

    sf::TcpListener listener;
    listener.setBlocking(false);

    if (listener.listen(MM_PORT) != sf::Socket::Status::Done)
    {
        Utils::printMsg("Failed to listen on port " + MM_PORT);
        return 1;
    }
    Utils::printMsg("MM Server listening on port " + MM_PORT);

    std::vector<Player> players;       

    while (window.isOpen())
    {
        // Keep the window responsive
        while (const std::optional event = window.pollEvent()) {
            // This event is triggered when the "x" button is pressed to close the window.
            if (event->is<sf::Event::Closed>()) {
                Utils::printMsg("Window closed...", MessageType::warning);
                window.close();
            }
            // This event checks key press and closes the window on "ESC".
            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if (keyPressed->scancode == sf::Keyboard::Scancode::Escape) {
                    Utils::printMsg("ESC pressed, closing window...", MessageType::warning);
                    window.close();
                }
            }
        }

        if (players.size() < 2)
        {
            Player np;
            np.socket.setBlocking(false);

            if (listener.accept(np.socket) == sf::Socket::Status::Done)
            {
                Utils::printMsg("Client connected: " + np.socket.getRemoteAddress().value().toString() + ":" + std::to_string(np.socket.getRemotePort()));
                players.push_back(std::move(np));
            }
        }


        for (int i = 0; i < players.size();)
        {
            Player& p = players[i];

            sf::Packet packet;
            sf::Socket::Status s = p.socket.receive(packet);

            if (s == sf::Socket::Status::NotReady)
            {
                ++i;
                continue;
            }
            if (s == sf::Socket::Status::Disconnected || s == sf::Socket::Status::Error)
            {
                Utils::printMsg("Client disconnected");
                players.erase(players.begin() + i);
                continue;
            }

            MMMessage msg{};
            if (!(packet >> msg))
            {
                Utils::printMsg("mm parse failed server side");
                players.erase(players.begin() + i);
                continue;
            }

            if (msg.type == MMMsgType::RegisterListenPort)
            {
                if (msg.port != 0)
                {
                    p.ip = p.socket.getRemoteAddress().value().toInteger();
                    p.listenPort = msg.port;
                    p.ready = true;
                    Utils::printMsg("Registered listen port: " + msg.port);
                }
            }
            ++i;
        }

        // two players ready and no match queued, match them
        if (!matchQueued && players.size() == 2 && players[0].ready && players[1].ready)
        {
            Player& p1 = players[0];
            Player& p2 = players[1];

            queueMM(p1, MMMessage{ MMMsgType::MatchFound, *p2.ip, *p2.listenPort, Role::Connect });
            queueMM(p2, MMMessage{ MMMsgType::MatchFound, *p1.ip, *p1.listenPort, Role::Listen });

            Utils::printMsg("Match found: A connects to B on port " + *p2.listenPort);
            matchQueued = true;
        }

        // try to send the front message in the queue (if queue is not empty)
        for (auto& p : players)
        {
            if (!trySendOne(p))
            {
                Utils::printMsg("Send failed");
                p.ready = false;
                p.listenPort.reset();
                matchQueued = false;
            }
        }

        // clear players when queued and both players send queue is empty
        if (matchQueued && players.size() == 2 && players[0].outbox.empty() && players[1].outbox.empty())
        {
            players.clear();
            matchQueued = false;
        }

        window.clear();
        window.display();
    }
}

