#pragma once

#include "World/Behaviours/MonoBehaviour.h"

class IRenderable : public World::Behaviours::MonoBehaviour {
protected:
    bool isActive{true};

    int layer{0};

public:
    virtual ~IRenderable() = default;

    int GetLayer() const{ return layer; }
    bool IsActive() const{ return isActive; }
};