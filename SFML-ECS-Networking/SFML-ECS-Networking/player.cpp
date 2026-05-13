#include "player.h"
#include <iostream>


Player::Player(int team, std::shared_ptr<Texture> texture, Vector2f startPos)
{
	this->team = team;
	playerSprite = std::make_unique<Sprite>(*texture);
	position = startPos;
	playerSprite->setPosition(position);
	playerSprite->setScale(Vector2f(scale, scale));
	playerSprite->setOrigin({ playerSprite->getLocalBounds().size.x / 2.f, 0 });
	lastSafePosition = position;
}

void Player::InitPlatforms(const std::vector<Platform>& plats)
{
	platforms = plats;
}

void Player::Update(float dt)
{
	float gravity = 960.f;
	
	if (isMoving.left)
	{
		xvel = -1;
		facing.left = true;
		facing.right = false;
	}
	else if (isMoving.right)
	{
		xvel = 1;
		facing.right = true;
		facing.left = false;
	}
	if (!(isMoving.left || isMoving.right))
	{
		xvel = 0;
	}
	if (isMoving.sprinting)
	{
		mSpeed = 250.f;
	}
	else
	{
		mSpeed = 150.f;
	}

	if ((isMoving.jump && jumpCounter < 2) && !holdsBall)
	{
		yvel = -400.f;
		onGround = false;
		jumpCounter++;
		isMoving.jump = false;
	}
	if (onGround) 
	{
		yvel = 0;
		jumpCounter = 0;

		
	}
	
	if (facing.right) playerSprite->setScale({ -scale, scale });
	else if(facing.left) playerSprite->setScale({ scale, scale });

	

	yvel += gravity * dt; 
	
	position.y += yvel * dt;

	position.x += xvel * mSpeed * dt;
	playerSprite->setPosition(position);
	CheckPlatformCollision();

}

//2nd player net update
void Player::UpdatePos(Vector2f pos, bool facingRight)
{
	if (facingRight)
	{
		facing.right = true;
		playerSprite->setScale({ -scale, scale });
	} 
	else 
	{
		facing.right = false;
		playerSprite->setScale({ scale, scale });
	}
	position = pos;
	playerSprite->setPosition(position);
}

void Player::CheckPlatformCollision()
{
	bool grounded = false;
	for (int i = 0; i < platforms.size(); i++) {
		grounded |= CollidePlatform(platforms.at(i));
	}
	onGround = grounded;
}

bool Player::CollidePlatform(const Platform& platform)
{
	FloatRect playerBounds = playerSprite->getGlobalBounds();
	FloatRect plat = platform.rect;

	std::optional<sf::FloatRect> result = plat.findIntersection(playerBounds);


	if (result.has_value()) {

		if ((team == 0 && platform.type == PlatType::WATER) ||
			(team == 1 && platform.type == PlatType::FIRE) ||
			(platform.type == PlatType::DEATH) ||
			(holdsBall && platform.type != PlatType::GROUND))
		{
			position = lastSafePosition;
			playerSprite->setPosition(position);
			return false;
		}
		else if (platform.type == PlatType::BALL_COLLIDE_ONLY)
		{
			return false;
		}


		Vector2f platC = plat.getCenter();
		Vector2f playerC = playerBounds.getCenter();
		Vector2f overlap = result->size;
		Vector2f delta = platC - playerC;

		// x axis
		if (overlap.x < overlap.y)
		{
			if (delta.x > 0.f)
			{
				position.x -= overlap.x;
			}
			else
			{
				position.x += overlap.x;
			}
		}
		//y axis
		else
		{
			//top plat
			if (delta.y > 0.f)
			{
				yvel = 0.f;
				position.y -= overlap.y;
				playerSprite->setPosition(position);
				return true;
			}
			//bottom plat
			else
			{
				yvel = 0.f;
				position.y += overlap.y;
			}
		}
		
	}
	playerSprite->setPosition(position);
	return false;

}


void Player::Render(RenderWindow& window) {
	window.draw(*playerSprite);
}