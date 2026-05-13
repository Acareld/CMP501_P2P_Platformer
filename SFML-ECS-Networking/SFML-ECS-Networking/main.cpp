/*	CMP425/501 Assessment Project Template.
* 
*	This is an template project that renders an empty SFML window.
*	Use this as a starting point of your final assessment.
*	There are two build configurations -- client and server. 
*	You can include/exclude source files for each configuration, 
*	if you need to build different versions of your game.
*/

#include <SFML\Graphics.hpp>
#include <SFML\Network.hpp>
#include <sstream>
#include <iomanip>
#include "utils.h"
#include "game.h"
#include "..\MatchmakingServer\MMMessage.h"
#include "PlayerMsg.h"
#include "NetManager.h"

const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;
const unsigned short LISTENER_PORT_1 = 53000;
const unsigned short LISTENER_PORT_2 = 53001;

int main(int argc, char* argv[]) {
	Utils::printMsg("Game startup...");

	// networking v1 prbly, command line arguments, dont mind for now, maybe later
	float rttP2 = 0.f;
	bool ready = false;
	int team = -1;
	bool player_1 = false;
	bool game_start = false;

	Game game;
	sf::Clock clock;
	sf::RenderWindow window(sf::VideoMode({ WINDOW_WIDTH, WINDOW_HEIGHT }), "CMP425/CMP501 - Assessment Template");
	auto netMgr = std::make_unique<NetManager>();


	if (!netMgr->listen(sf::Socket::AnyPort))
	{
		Utils::printMsg("Error while listening");
		return 0;
	}
	unsigned short myPort = static_cast<std::uint16_t>(netMgr->getListenPort());

	sf::TcpSocket mm;
	MMMessage match = netMgr->mmHandshake(mm, myPort);



	if (match.type == MMMsgType::MatchFound)
	{
		if (match.role == Role::Connect)
		{
			netMgr->connect(IpAddress(match.ip), match.port);

			Packet pingPacket = netMgr->receive().value();

			if (!netMgr->send(pingPacket)) Utils::printMsg("Error while sending ping pcket back");
			player_1 = true;

			game.AddPlayer(0, { 50, 650 });
			game.AddPlayer(1, { 40, 650 });
		}
			
		else
		{
			netMgr->accept();

			PlayerMsg msg;
			msg.id = MsgType::PING;
			Packet pingPacket;
			pingPacket << msg.id;
			Packet response;
			PlayerMsg responseMsg;

			clock.restart();
			float t1 = 0.f;
			if (!netMgr->send(pingPacket)) Utils::printMsg("Error while sending ping msg p2");
			response = netMgr->receive().value(); 
			if (!(response >> responseMsg.id)) Utils::printMsg("Error while reading ping response packet");
			float t2 = clock.getElapsedTime().asMilliseconds();
			rttP2 = t2;

			game.AddPlayer(1, { 40, 650 });
			game.AddPlayer(0, { 50, 650 });
		}
			
	} 
	else 
	{
		Utils::printMsg("MM has failed");
		return 0;
	}

	// Prepare window.
	window.setFramerateLimit(60);	//Request 60 frames per second
	Utils::printMsg("Window ready...");
	window.setKeyRepeatEnabled(false);


	sf::Clock gameTime;
	// Custom clear colour for the window (light blue).
	sf::Color clear_colour(135, 206, 250);
	
	float game_time = 0.f;
	
	// ping
	float timeOffset = 0.f;

	bool is_connectedOut = false;
	bool is_connectedIn = false;

	//game.AddPlayer(0, { 50, 650 });

	while (window.isOpen()) {
		// Calculate dt.
		float dt = clock.restart().asSeconds();
		dt = std::min(dt, 0.05f);
		// Handle window events (e.g. key press).
		while (const std::optional event = window.pollEvent())	{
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
			game.HandleEvents(event, window);
		}

		Packet gamePacket;

		if (!game_start)
		{
			if (player_1)
			{
				PlayerMsg msg;
				msg.id = MsgType::GAME_START;
				game_time = 0.f;
				gamePacket << msg.id;
				if (!netMgr->send(gamePacket)) Utils::printMsg("Error while sending start game msg");
			}
			else
			{
				PlayerMsg msg;
				gamePacket = netMgr->receive().value(); 
				gameTime.restart();
				timeOffset = rttP2 * 0.5f * 0.001f; // convert to seconds
			}
			game_start = true;
			gameTime.restart();
			netMgr->setNonBlocking();
			game.InitNetworking(std::move(netMgr));
		}
		game_time = timeOffset + gameTime.getElapsedTime().asSeconds();

		game.Update(dt, game_time);

		window.clear(clear_colour);
		game.Render(window);

		window.display();		
	}

	return 0;
}

