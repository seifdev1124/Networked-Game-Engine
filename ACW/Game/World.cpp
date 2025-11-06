#include "World.h"
#include "IRenderHelpers.h"
#include "IGuiHelpers.h"
#include <iostream>
#include "glm/gtx/string_cast.hpp"
#include <algorithm>
#include <random>
#include <chrono>
#include "MessageStruct.h"
#include "NetworkManager.h"

World* World::instance = nullptr;

World::World()
{
	if (instance == nullptr) {
		instance = this;
	}
	InitObjects();
}

World::~World()
{

}

void World::InitObjects()
{
	for (int i = 0; i < GRID_WIDTH; i++)
	{
		m_GridHeights[i][0] = 2;
		m_GridHeights[i][GRID_DEPTH - 1] = 2;
	}

	for (int i = 0; i < GRID_DEPTH; i++)
	{
		m_GridHeights[0][i] = 2;
		m_GridHeights[GRID_WIDTH - 1][i] = 2;
	}

	glm::vec3 colours[3] = { glm::vec3(1, 0, 0), glm::vec3(0, 1, 0), glm::vec3(0, 0, 1) };

	for (int i = 0; i < GRID_WIDTH; i++)
	{
		for (int j = 0; j < GRID_DEPTH; j++)
		{
			m_GridColours[i][j] = glm::vec3(0.52f, 0.52f, 0.52f);
		}
	}

	drum = new Pipe();
	drum->SetPosition(glm::vec3(25, 1, 25));

	blade = new Blade();
	blade->SetPosition(glm::vec3(25, 3, 30));
}

void World::Update(float pSeconds)
{
	if (startSpawning)
	{
		spawnTimer += pSeconds;
		if (spawnTimer >= 0.01f)
		{
			CreateNewSetOfBalls();
			spawnTimer = 0;
		}
	}

	if (startSendingBallPos)
	{
		newtorkIntervalTimer += pSeconds;
		if (newtorkIntervalTimer >= 0.5f)
		{
			SendBallData();
			newtorkIntervalTimer = 0;
		}
	}

	blade->Update(pSeconds);

	//For Updating Projectiles
	for (int i = 0; i < m_Projectiles.size(); i++)
	{
		m_Projectiles[i]->Update(pSeconds);
	}

	//Collisions
	BallToBallCollision();
	BallToWallCollision();
}

void World::UpdatePlayerCount(const int latestPlayer)
{
	noOfPlayersInGame += latestPlayer;
}

void World::SetBallColor(const std::string ballColor)
{
	if (ballColor == "Red")
	{
		playerBallColor = vec3(1, 0, 0);
		playerBallColorString = ballColor;
	}

	else if (ballColor == "Blue")
	{
		playerBallColor = vec3(0, 0, 1);
		playerBallColorString = ballColor;
	}

	else if (ballColor == "Green")
	{
		playerBallColor = vec3(0, 1, 0);
		playerBallColorString = ballColor;
	}
}

void World::SetOpponentBallColor(const std::string ballColor)
{
	if (ballColor == "Red")
	{
		OpponentBallColor = vec3(1, 0, 0);
		OpponentBallColorString = ballColor;
	}

	else if (ballColor == "Blue")
	{
		OpponentBallColor = vec3(0, 0, 1);
		OpponentBallColorString = ballColor;
	}

	else if (ballColor == "Green")
	{
		OpponentBallColor = vec3(0, 1, 0);
		OpponentBallColorString = ballColor;
	}
}

void World::SendBallData()
{
	std::vector<Message> ballPositions;

	// Populate ballPositions vector with ball position messages
	for (int i = 0; i < m_Projectiles.size(); ++i)
	{
		Message ballMessage;
		ballMessage.messageType = MessageType::BallPositionDetail;

		ballMessage.x = m_Projectiles[i]->GetPosition().x;
		ballMessage.y = m_Projectiles[i]->GetPosition().y;
		ballMessage.z = m_Projectiles[i]->GetPosition().z;
		ballMessage.id = m_Projectiles[i]->id;

		// Add ball message to vector
		ballPositions.push_back(ballMessage);
	}

	for (const auto& ball : ballPositions)
	{
		// Send each ball position message
		NetworkManager::instance->Send(ball);
	}
}

void World::UpdateLocationOfBalls(int id, int x, int y, int z)
{
	for (int i = 0; i < m_Projectiles.size(); i++)
	{
		if (m_Projectiles[i]->id == id)
		{
			m_Projectiles[i]->SetPosition(vec3(x, y, z));
		}
	}
}

void World::Reset()
{
	for (auto ballPtr : m_Projectiles) {
		// Delete the Ball object pointed by the pointer
		delete ballPtr;
	}

	// Clear the vector after deleting all items
	m_Projectiles.clear();
	ballPerPlayer = 0;
	ballCount = 0;
	startSpawning = false;
	startSendingBallPos = false;
}


void World::Render(const IRenderHelpers& pHelper) const
{
	pHelper.Render(this);
	pHelper.Render(blade);


	if(World::instance->showdrum)
		pHelper.Render(drum);
	//For Rendering Balls
	for (int i = 0; i < m_Projectiles.size(); i++)
	{
		pHelper.Render(m_Projectiles[i]);
	}
}

void World::RenderGui(const IGuiHelpers& pHelper)
{
	pHelper.RenderGui(this);
}


void World::CreateNewSetOfBalls()
{
	if (ballCount >= ballPerPlayer * 2)
	{
		if (isServer)
		{
			startSendingBallPos = true;
		}

		return;
	}


	ballCount++;
	Ball* newBall = new Ball();
	newBall->id = ballCount;
	newBall->PrepareBall();
	AddBalls(newBall);

	if (ballCount <= ballPerPlayer)
	{
		if (isServer)
			newBall->GetColour() = playerBallColor;
		else
			newBall->GetColour() = OpponentBallColor;
	}
	else
	{
		if (isServer)
			newBall->GetColour() = OpponentBallColor;
		else
			newBall->GetColour() = playerBallColor;
	}
}

void World::AddBalls(Ball* ball)
{
	m_Projectiles.push_back(ball);
}

void World::RemoveProjectiles(Ball* ball)
{
	m_Projectiles.erase(remove(m_Projectiles.begin(), m_Projectiles.end(), ball), m_Projectiles.end());
}

//Checks all the ball collision with walls
void World::BallToWallCollision()
{
	for (int i = 0; i < m_Projectiles.size(); i++)
	{
		if (m_Projectiles[i]->GetPosition().x < 1 || (m_Projectiles[i]->GetPosition().x > GRID_WIDTH - 1))
		{
			vec3 normal = vec3(1.0, 0.0, 0.0);
			m_Projectiles[i]->SetVelocity((m_Projectiles[i]->GetVelocity() - 2.f * (normal * m_Projectiles[i]->GetVelocity()) * normal));
		}
		else if (m_Projectiles[i]->GetPosition().z < 1 || m_Projectiles[i]->GetPosition().z > GRID_DEPTH - 1)
		{
			vec3 normal = vec3(0.0, 0.0, 1.0);
			m_Projectiles[i]->SetVelocity((m_Projectiles[i]->GetVelocity() - 2.f * (normal * m_Projectiles[i]->GetVelocity()) * normal));
		}
	}
}

//Checks collision between all the balls
void World::BallToBallCollision()
{
	for (int i = 0; i < m_Projectiles.size(); i++)
	{
		for (int j = i + 1; j < m_Projectiles.size(); j++)
		{
			vec3 v = m_Projectiles[i]->GetPosition() - m_Projectiles[j]->GetPosition();
			float distance = length(v);

			// Check for collision
			if (distance < m_Projectiles[i]->GetRadius() + m_Projectiles[j]->GetRadius())
			{
				// Calculate collision normal
				vec3 normal = normalize(v);

				// Calculate relative velocity
				vec3 relativeVel = m_Projectiles[i]->GetVelocity() - m_Projectiles[j]->GetVelocity();

				// Calculate impulse
				float impulse = dot(normal, relativeVel) * (2.0f / (m_Projectiles[i]->GetMass() + m_Projectiles[j]->GetMass()));

				// Apply impulse to change velocities
				m_Projectiles[i]->SetVelocity(m_Projectiles[i]->GetVelocity() - impulse * m_Projectiles[j]->GetMass() * normal);
				m_Projectiles[j]->SetVelocity(m_Projectiles[j]->GetVelocity() + impulse * m_Projectiles[i]->GetMass() * normal);

				// Separate the balls to avoid penetration
				float overlap = m_Projectiles[i]->GetRadius() + m_Projectiles[j]->GetRadius() - distance;
				m_Projectiles[i]->Translate(overlap * 0.5f * normal);
				m_Projectiles[j]->Translate(-overlap * 0.5f * normal);
			}
		}
	}
}


