#include "Blade.h"
#include "IRenderHelpers.h"
#include "IGuiHelpers.h"

Blade::Blade()
{
	glm::vec3& colour = GetColour();
	colour.x = 0.53f;
	colour.y = 0.85f;
	colour.z = 0.0f;

	m_Radius = 1;
}

void Blade::Render(const IRenderHelpers& pHelper) const
{
    pHelper.Render(this);
}

void Blade::RenderGui(const IGuiHelpers& pHelper)
{
    pHelper.RenderGui(this);
}

void Blade::Update(float pDeltaTime)
{
	Rotate(0.1f, glm::vec3(0, 1, 0) );
}
