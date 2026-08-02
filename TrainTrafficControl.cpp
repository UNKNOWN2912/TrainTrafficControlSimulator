#include "Grid.hpp"
#include "Script.hpp"
#include "ShapeRenderer.hpp"
#include <cstring>
#include <unistd.h>

#include "CursorScript.cpp"      // NOLINT
#include "RailSpawnerScript.cpp" // NOLINT

const char *const deviceTypeString[] =
    {
        "None",
        "Dedicated",
        "Integrated",
        "VirtualGpu",
        "Cpu",
};

struct PushData
{
    glm::vec2 gridSize;
    glm::vec2 resolution;
    glm::vec4 forground;
    glm::vec4 background;
    float thickness;
};

template <typename ScriptClass, typename... Args>
ScriptComponent &AddScript(Entity entity, Args &&...args)
{
    ScriptComponent &component = entity.AddComponent<ScriptComponent>();

    component.script = new ScriptClass(std::forward<Args>(args)...);
    component.script->mEntity = entity;

    return component;
}

class Game : public Application
{
public:
    void OnInitialize() override
    {
        RendererSpecification specification = GetRendererSpecification();
        specification.deviceType = DeviceType::Dedicated;
        specification.presentationFormat = ImageFormat::BGRA8UNORM;
        SetRendererSpecification(specification);

        Renderer::SetResolution({1920, 1080});
    }

    void OnStart() override
    {
        GetWindow().SetFullscreen(true);

        TextRenderer::Initialize();

        mMainFont = FontManager::Load("Fonts/BebasNeue-Regular.ttf", 256);

        Light::Initialize();

        SetUpCamera();
        mSurface = Renderer::CreateSurface(GetWindow(), ImageFormat::BGRA8UNORM);

        std::vector<Vertex> vertices =
            {
                {{1, 1, 0.0}, {0, 0}, {}, {}, {}},
                {{1, -1, 0.0}, {0, 0}, {}, {}, {}},
                {{-1, -1, 0.0}, {0, 0}, {}, {}, {}},
                {{-1, 1, 0.0}, {0, 0}, {}, {}, {}},
            };

        std::vector<uint32_t> indices =
            {
                0,
                1,
                2,
                2,
                3,
                0,
            };

        mFullscreenMeshID = MeshManager::CreateMesh(vertices, indices);

        Material material;
        material.shader = ShaderManager::Load("Shaders/grid.vert.spv", "Shaders/grid.frag.spv");
        material.cullMode = CullMode::None;
        material.enableBlending = false;
        material.enableDepthWrite = false;
        material.enableDepthTest = false;

        mGridMaterialID = MaterialManager::AddMaterial(material);
        mShapeRenderer.Initialize();

        mGrid.SetCellSize({0.01, 0.01});

        mCursorEntity = mScene.CreateEntity("Cursor");
        mCursorEntity.AddComponent<Quad2D>();
        AddScript<CursorScript>(mCursorEntity, mGrid, mCamera);

        Entity railSpawner = mScene.CreateEntity("RailSpawner");
        AddScript<RailSpawnerScript>(railSpawner, mCamera, mGrid);

        for (auto [entity, script] : mScene.GetEntities<ScriptComponent>())
        {
            script.script->OnStart();
        }
    }

    void RenderBackground()
    {
        const Mesh &mesh = *MeshManager::GetMesh(mFullscreenMeshID);
        const Material &material = MaterialManager::GetMaterial(mGridMaterialID);

        RenderCommand renderCommand;
        renderCommand.vertexBuffer = &mesh.GetVertexBuffer();
        renderCommand.indexBuffer = &mesh.GetIndexBuffer();
        renderCommand.descriptorCount = 3;
        renderCommand.descriptors[0] = &TextureManager::GetDescriptor();
        renderCommand.descriptors[1] = &Renderer::GetBufferDescriptor();
        renderCommand.descriptors[2] = &Renderer::GetShadowMapDescriptor();
        renderCommand.pipeline = &Renderer::GetShaderPipeline(material.shader);
        renderCommand.indexCount = mesh.GetIndexBuffer().capacity / sizeof(uint32_t);

        renderCommand.pipelineSettings.cullMode = material.cullMode;
        renderCommand.pipelineSettings.enableDepthTest = material.enableDepthTest;
        renderCommand.pipelineSettings.enableDepthWrite = material.enableDepthWrite;

        Transform transform;

        PushData data{};
        data.gridSize = mGrid.GetCellSize();
        data.resolution = glm::vec2(GetWindow().GetSize());
        data.thickness = 0.01f;
        data.forground = HexColor4("#e0efff");
        data.background = HexColor4("#3c5d69ff");

        memcpy(renderCommand.pushContantData, &data, sizeof(data));
        renderCommand.pushContantSize = sizeof(data);
        Renderer::Submit(renderCommand);
    }

    void OnUpdate() override
    {

        mCamera.SetZoom(glm::mix(mCamera.GetZoom(), mZoom, 0.1f));
        mCamera.SetAspectRatio(float(GetWindow().GetSize().x) / float(GetWindow().GetSize().y));
        mCamera.Calculate();

        mGrid.SetCellSize(glm::vec2(0.1));

        for (auto [entity, script] : mScene.GetEntities<ScriptComponent>())
        {
            script.script->OnUpdate();
        }

        TextRenderer::SetCamera(mCamera);

        Renderer::BeginFrame(mCamera);

        RenderBackground();

        std::string str = std::format("FPS: {}\nTime: {:.2f}\nDelta Time: {:.2f}ms\nWindow Size: {}x{}\nDevice Type: {}",
                                      GetFps(), GetElapsedTime(), GetDeltaTime() * 1000, GetWindow().GetSize().x, GetWindow().GetSize().y,
                                      deviceTypeString[(uint32_t)Renderer::GetSpecification().deviceType]);

        TextRenderer::DrawText(mMainFont, str);

        TextRenderer::Flush();

        for (const auto &[entity, quad] : mScene.GetEntities<Quad2D>())
        {
            mShapeRenderer.DrawQuad(quad);
        }

        for (const auto &[entity, circle] : mScene.GetEntities<Circle2D>())
        {
            mShapeRenderer.DrawCircle(circle);
        }

        for (const auto &[entity, line] : mScene.GetEntities<Line2D>())
        {
            mShapeRenderer.DrawLine(line);
        }

        mShapeRenderer.Flush();

        Renderer::EndFrame(glm::vec4(0.00, 0.30, 0.67, 0));

        Renderer::Present(mSurface);
    }

    void OnEnd() override
    {

        for (auto [entity, script] : mScene.GetEntities<ScriptComponent>())
        {
            script.script->OnEnd();
        }

        Light::Terminate();
    }

    void OnKeyPress(Key key) override
    {
        if (key == Key::Escape)
        {
            Close();
        }
        else if (key == Key::F11)
        {
            GetWindow().SetFullscreen(!GetWindow().IsFullscreen());
        }
    }

    void OnScroll(const glm::vec2 &scroll) override
    {
        mZoom += scroll.y;
        mZoom = glm::clamp(mZoom, 1.f, 100.f);
        mSpeed = 0.001f * mZoom;
    }

    void OnMouseMove(const glm::vec2 &position, const glm::vec2 &offset) override
    {
        ShowCursor();

        if (mMouseRightPress)
        {
            HideCursor();
            glm::vec3 displacement = glm::vec3(-offset.x, offset.y, 0) * mSpeed;
            mCamera.SetPosition(mCamera.GetPosition() + displacement);
        }

        mMouseWorldPos = position / glm::vec2(GetWindow().GetSize());
        mMouseWorldPos = mMouseWorldPos * 2.f - 1.f;

        mMouseWorldPos = glm::vec3(mCamera.GetInverse() * glm::vec4(mMouseWorldPos, 0.f, 1.f));

        if (mMouseLeftPress)
        {
            // mEditEndPos = mGrid.GetClosestPosition(mMouseWorldPos);
        }

        for (auto [entity, script] : mScene.GetEntities<ScriptComponent>())
        {
            script.script->OnMouseMove(position, offset);
        }
    }

    void OnMouseButtonPress(MouseButton button) override
    {

        switch (button)
        {
        case MouseButton::Left:
            mMouseLeftPress = true;
            break;
        case MouseButton::Right:
            mMouseRightPress = true;
            break;
        case MouseButton::Middle:
            mMouseMiddlePress = true;
            break;
        }

        for (auto [entity, script] : mScene.GetEntities<ScriptComponent>())
        {
            script.script->OnMousePress(button);
        }
    }

    void OnMouseButtonRelease(MouseButton button) override
    {
        switch (button)
        {
        case MouseButton::Left:
            mMouseLeftPress = false;
            break;
        case MouseButton::Right:
            mMouseRightPress = false;
            break;
        case MouseButton::Middle:
            mMouseMiddlePress = false;
            break;
        }

        for (auto [entity, script] : mScene.GetEntities<ScriptComponent>())
        {
            script.script->OnMouseRelease(button);
        }
    }

    void OnWindowResize(const glm::uvec2 & /*size*/) override
    {
        Renderer::ResizeSurface(mSurface, ImageFormat::BGRA8UNORM);
    }

private:
    void SetUpCamera()
    {
        mCamera.SetCameraType(CameraType::Orthographic);
        mCamera.SetAspectRatio(float(GetWindow().GetSize().x) / float(GetWindow().GetSize().y));
        mCamera.SetZoom(1.f);
    }

private:
    Camera mCamera;
    Surface mSurface;
    ShapeRenderer mShapeRenderer;
    Grid2D mGrid;
    Scene mScene;

    Entity mCursorEntity;

    float mZoom = 1.f;
    float mSpeed = 0.01f;

    bool mMouseLeftPress = false;
    bool mMouseRightPress = false;
    bool mMouseMiddlePress = false;

    glm::vec2 mMouseWorldPos = glm::vec2(0);
    glm::vec2 mEditStartPos = glm::vec2(0);
    glm::vec2 mEditEndPos = glm::vec2(0);

    MeshID mFullscreenMeshID = INVALID_MESH_ID;
    MaterialID mGridMaterialID = INVALID_MATERIAL_ID;
    FontID mMainFont = INVALID_FONT_ID;
};

CREATE_APPLICATION(Game)