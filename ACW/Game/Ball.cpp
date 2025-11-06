#include "Ball.h"
#include "World.h"
#include "IRenderHelpers.h"
#include "IGuiHelpers.h"

Ball::Ball()
{

}

void Ball::Render(const IRenderHelpers& pHelper) const
{
	pHelper.Render(this);
}

void Ball::RenderGui(const IGuiHelpers& pHelper)
{
	pHelper.RenderGui(this);
}

void Ball::Update(float pDeltaTime)
{
	if (GetPosition().y <= 1.f)
	{
		float y = 1.f;
		SetPosition(vec3(GetPosition().x, y, GetPosition().z));
	}
	Translate(m_Velocity * pDeltaTime);
	UpdateProjectile(pDeltaTime);
	CheckCollisionWithGround();
}

void Ball::UpdateProjectile(float deltaTime)
{
	vec3 acceleration = m_ForceApplied / m_Mass;
	m_Velocity = m_Velocity + (acceleration * (deltaTime) * 5.f);
    m_Velocity = glm::clamp(m_Velocity, -50.f, 50.f);
	SetPosition(GetPosition() + (m_Velocity * deltaTime));
}

void Ball::PrepareBall()
{
	Translate(glm::vec3(20,1,20));
	m_Radius = 0.5f;
	GetColour() = World::instance->GetBallColor();
	vec3 targetDirection = normalize(glm::vec3(10,1,10));
	m_Velocity = vec3(targetDirection.x, targetDirection.y, targetDirection.z) * 13.f;
}

//Collision with ground and response
void Ball::CheckCollisionWithGround()
{
	if (m_BounceCount >= m_MaxBounceCount)
	{
		m_ForceApplied = vec3(0);
		SetVelocity(m_ForceApplied);
	}
	else
	{
		float distanceFromGround = GetPosition().y - m_Ground.GetPosition().y ;

		if (distanceFromGround < 0.9f)
		{
			m_BounceCount++;
			float dotProduct = dot(m_Normal, m_Velocity);
			m_Velocity = m_Velocity - (1 + m_CoefficientOfRestitution) * (dotProduct)*m_Normal;
			SetVelocity(m_Velocity);
		}
	}
}
