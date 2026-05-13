#include "Throwable.h"
#include "platform.h"

#include <iostream>

using namespace sf;

Throwable::Throwable(Vector2f startPos) {
	this->pos = startPos;
	sprite.setRadius(radius);
	sprite.setOrigin({ radius,radius });
	sprite.setFillColor(Color::Green);
	sprite.setPosition(pos);
	lastSafePosition = pos;
}

void Throwable::InitPlatforms(const std::vector<Platform>& plats)
{
	platforms = plats;
}

void Throwable::Update(float dt)
{
	
	if (regrabCD > 0.f) regrabCD = std::max(0.f, regrabCD - dt);
	
	if (state == State::Held)
	{
		sprite.setPosition(pos);
		return;
	}
	// fixed accumulator for deterministic physics currently at 120Hz
	float fixed = 1.f / 120.f;
	acc += dt;

	while (acc >= fixed)
	{
		vel.y += gravity * fixed;
		pos += vel * fixed;
		acc -= fixed;
		CheckPlatformCollision();
	}

	

	if (onGround)
	{
		vel.x = 0.f;
		vel.y = 0.f;
	}

	sprite.setPosition(pos);

	
}

void Throwable::Render(RenderWindow& window)
{
	window.draw(sprite);
}

bool Throwable::isOwner(int ownerId)
{
	if (owner.has_value())
	{
		return owner.value() == ownerId;
	}
	return false;
}

void Throwable::PickUp(int ownerId)
{
	// if ball should not be pickupable, add !CanPickup() || check
	if (regrabCD > 0.f) return;
	owner = ownerId;
	state = State::Held;
	vel = { 0.f,0.f };
	onGround = false;
}

void Throwable::HoldAt(Vector2f handPos)
{
	pos = handPos;
	sprite.setPosition(pos);
}

void Throwable::Drop()
{
	owner.reset();
	state = State::Idle;
}


void Throwable::ThrowWith(Vector2f v0, Vector2f startPos)
{
	owner.reset();
	state = State::Thrown;
	pos = startPos;
	sprite.setPosition(pos);
	vel = v0 * throwPower;
	onGround = false;
	regrabCD = 0.15f;
}

void Throwable::CheckPlatformCollision()
{
	bool grounded = false;
	for (int i = 0; i < platforms.size(); i++) {
		grounded |= CollidePlatform(platforms.at(i));
	}
	onGround = grounded;
	
	if (state == State::Thrown && onGround)
	{
		state = State::Idle;
	}
}

bool Throwable::CollidePlatform(const Platform& platform)
{
	FloatRect throwableBounds({ pos.x - radius, pos.y - radius }, { radius * 2.f, radius * 2.f });
	
	FloatRect plat = platform.rect;

	std::optional<sf::FloatRect> result = plat.findIntersection(throwableBounds);

	if (result.has_value()) 
	{
		if (platform.type == PlatType::FIRE || 
			platform.type == PlatType::WATER ||
			platform.type == PlatType::DEATH)
		{
			pos = lastSafePosition;
			sprite.setPosition(pos);
			vel.x = 0.f;
			return false;
		}

		Vector2f platC = plat.getCenter();
		Vector2f throwCenter = throwableBounds.getCenter();
		Vector2f overlap = result->size;
		Vector2f delta = platC - throwCenter;

		float eps = 0.0005f;

		bool resolveX, resolveY;
		if (overlap.x + eps < overlap.y) 
		{
			resolveX = true;
			resolveY = false;
		}
		else if (overlap.y + eps < overlap.x)
		{
			resolveX = false;
			resolveY = true;
		}
		else
		{
			resolveY = std::abs(delta.y) >= std::abs(delta.x);
			resolveX = !resolveY;
		}

		// x axis
		if (resolveX)
		{
			if (delta.x > 0.f)
			{
				pos.x -= overlap.x;
			}
			else
			{
				pos.x += overlap.x;

			}
			vel.x = 0.f;
		}
		//y axis
		else
		{
			//top plat
			if (delta.y > 0.f)
			{
				vel.y = 0.f;
				pos.y -= overlap.y;
				sprite.setPosition(pos);
				return true;
			}
			//bottom plat
			else
			{
				vel.y = 0.f;
				pos.y += overlap.y;
			}
		}

	}
	sprite.setPosition(pos);

	return false;

}