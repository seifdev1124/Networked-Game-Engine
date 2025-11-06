#pragma once
#include "GameEntity.h"
#include <iostream>

using namespace glm;

class Blade : public GameEntity
{
private:



public:
    Blade();


    vec3 GetPosition() const
    {
        mat4 model = GetModel();
        vec3 translation(model[3][0], model[3][1], model[3][2]);
        return translation;
    }

private:

public:

    void Render(const IRenderHelpers&) const;
    void RenderGui(const IGuiHelpers&);
    void Update(float pDeltaTime);
};

