#pragma once
#include <Engine.hpp>

#define NON_COPYABLE_SCRIPT(ScriptClass)                  \
    ScriptClass() = delete;                               \
    ScriptClass &operator=(const ScriptClass &) = delete; \
    ScriptClass &operator=(ScriptClass &&) = delete;      \
    ScriptClass(const ScriptClass &) = delete;            \
    ScriptClass(const ScriptClass &&) = delete;           \
    ~ScriptClass() = default;

class Script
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

    virtual void OnMouseMove(const glm::vec2 &position, const glm::vec2 &offset)
    {
    }

    virtual void OnMousePress(MouseButton button)
    {
    }

    virtual void OnMouseRelease(MouseButton button)
    {
    }

    Entity mEntity;

protected:
    template <typename T, typename... Args>
    T &AddComponent(Args... args)
    {
        return mEntity.AddComponent<T>(args...);
    }

    template <typename T>
    T &GetComponent()
    {
        return mEntity.GetComponent<T>();
    }

    Scene &GetScene()
    {
        return mEntity.GetParentScene();
    }

    Window &GetWindow() const
    {
        return Application::GetInstance()->GetWindow();
    }

    Camera &GetActiveCamera()
    {
        return Renderer::GetCamera();
    }

    void HideCursor()
    {
        Application::GetInstance()->HideCursor();
    }

    void ShowCursor()
    {
        Application::GetInstance()->ShowCursor();
    }
};

struct ScriptComponent
{
    Script *script;
};