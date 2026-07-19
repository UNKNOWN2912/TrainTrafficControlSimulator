#pragma once
#include "EntityComponentSystem/EntityComponentSystem.hpp"
#include "Input/Keyboard.hpp"
#include "Input/Mouse.hpp"
#include <glm/glm.hpp>

struct Script
{
public:
    virtual void OnStart()
    {
    }

    virtual void OnUpdate()
    {
    }

    virtual void OnEnd()
    {
    }

    virtual void OnKeyPress(Key key)
    {
    }

    virtual void OnKeyRelease(Key key)
    {
    }

    virtual void OnMousePress(MouseButton button)
    {
    }

    virtual void OnMouseRelease(MouseButton button)
    {
    }

    virtual void OnMouseMove(const glm::vec2 &position, const glm::vec2 &offset)
    {
    }

    virtual void OnScroll()
    {
    }

    void SetEntity(Entity entity)
    {
        mEntity = entity;
    }

    Entity GetEntity()
    {
        return mEntity;
    }

    const Scene &GetScene() const
    {
        return mEntity.GetParentScene();
    }

    Scene &GetScene()
    {
        return mEntity.GetParentScene();
    }

    template <typename T, typename... Args>
    T &AddComponent(Args... args)
    {
        return mEntity.AddComponent<T>(args...);
    }

    template <typename T, typename... Args>
    T &GetComponent(Args... args)
    {
        return mEntity.GetComponent<T>(args...);
    }

    template <typename T, typename... Args>
    const T &GetComponent(Args... args) const
    {
        return mEntity.GetComponent<T>(args...);
    }

private:
    Entity mEntity;
};