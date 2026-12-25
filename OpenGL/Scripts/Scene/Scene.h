/// @file Scene.h
/// @brief 场景：管理 GameObject 生命周期，并提供快捷创建（相机 / 网格 / 光源 / 模型加载）。

#pragma once

#include "GameObject.h"
#include "LightComponent.h"
#include "LightUBO.h"
#include "CameraComponent.h"
#include "PBRMaterial.h"
#include "Model.h"

/// @brief 场景：拥有并管理本场景所有 GameObject。
class Scene
{
public:
    Scene() = default;
    ~Scene() = default;
    
    /// @brief 禁止拷贝
    //禁止拷贝
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    /// @brief 创建一个空的 GameObject（默认带 Transform）
    /// @param name 物体名
    /// @return 新物体的裸指针（生命周期由 Scene 管理）
    //创建游戏物体
    GameObject* CreateGameObject(const std::string& name = "GameObject")
    {
        std::unique_ptr<GameObject> gameObject = std::make_unique<GameObject>(name);
        GameObject* rawPtr = gameObject.get();
        m_GameObjects.push_back(std::move(gameObject));
        return rawPtr;
    }

    /// @brief 请求销毁 GameObject（入延迟销毁队列，帧末统一处理）
    //通过指针销毁游戏物体，改为延迟销毁，在帧末统一回收
    void DestroyGameObject(GameObject* gameObject)
    {
        if (!gameObject) return;

        auto it = std::find(m_PendingDestroy.begin(), m_PendingDestroy.end(), gameObject);
        //若物体不在销毁队列中，则加入销毁队列
        if (it == m_PendingDestroy.end())
        {
            m_PendingDestroy.push_back(gameObject);
        }
    }

    /// @brief 按名称查找物体，找不到返回 nullptr
    //通过名称寻找游戏物体(返回第一个匹配的)
    GameObject* FindGameObjectByName(const std::string& name)
    {
        for (const auto& obj : m_GameObjects)
        {
            if (obj->GetName() == name)
            {
                return obj.get();
            }
        }
        return nullptr;
    }

    /// @brief 每帧逻辑更新所有物体，并处理销毁队列
    //每帧更新所有物体(逻辑更新)
    void OnUpdate(float deltaTime)
    {
        for (auto& obj : m_GameObjects)
        {
            obj->Update(deltaTime);
        }

        //处理销毁队列
        ProcessPendingDestroy();
    }

    // //每帧渲染所有物体
    // void OnRender()
    // {
    //     for (auto& obj : m_GameObjects)
    //     {
    //         obj->Render();
    //     }
    // }

    /// @brief 清空场景中的所有物体
    //清空场景中的所有游戏物体
    void Clear()
    {
        m_GameObjects.clear();
    }

    /// @brief 获取所有物体（只读）
    //获取所有游戏物体
    const std::vector<std::unique_ptr<GameObject>>& GetGameObjects() const { return m_GameObjects; }    
    /// @brief 获取所有 MeshRenderer
    //获取所有MeshRenderer
    const std::vector<MeshRenderer*>& GetMeshRenderers() const { return m_MeshRenderers; }

    /// @brief 创建一个相机物体（默认透视 45° / 16:9 / 0.1~1000）
    /// @param name 物体名
    GameObject* CreateCamera(const std::string& name = "Camera")
    {
        std::unique_ptr<GameObject> camera = std::make_unique<GameObject>(name);
        CameraComponent* cameraComp = camera->AddComponent<CameraComponent>();
        cameraComp->SetPerspective(45.0f, 16.0f / 9.0f, 0.1f, 1000.0f);
        GameObject* rawPtr = camera.get(); //必须在move前获取原始指针,否则原地址被释放会变成垃圾地址
        m_GameObjects.push_back(std::move(camera));
        return rawPtr;
    }

    /// @brief 利用程序化 Cube 创建一个带 MeshRenderer 的物体
    template<typename MaterialType, typename... Args>
    GameObject* CreateCube(const std::string& name = "Cube", Args&&... args)
    {
        std::shared_ptr<Mesh> cubeMesh = Mesh::CreateCube();
        
        return Create3DObject<MaterialType>(name, cubeMesh, std::forward<Args>(args)...);
    }

    /// @brief 利用程序化 XZ 平面创建一个带 MeshRenderer 的物体
    /// @param size 平面边长
    template<typename MaterialType, typename... Args>
    GameObject* CreatePlane(const std::string& name = "Plane", float size = 5.0f, Args&&... args)
    {
        std::shared_ptr<Mesh> planeMesh = Mesh::CreatePlane_XZ(size);
       
        return Create3DObject<MaterialType>(name, planeMesh, std::forward<Args>(args)...);
    }

    /// @brief 利用程序化球体创建一个带 MeshRenderer 的物体
    /// @param segments 经纬向分段数
    template<typename MaterialType, typename... Args>
    GameObject* CreateSphere(const std::string& name = "Sphere", int segments = 24, Args&&... args)
    {
        std::shared_ptr<Mesh> sphereMesh = Mesh::CreateSphere(segments);

        return Create3DObject<MaterialType>(name, sphereMesh, std::forward<Args>(args)...);
    }

    /// @brief 用给定 Mesh 与材质构造一个带 MeshRenderer 的物体
    /// @tparam MaterialType 材质类型
    /// @param mesh 网格
    /// @param args 传给材质构造函数的参数
    template<typename MaterialType, typename... Args> //变参模板以满足不同材质对不同参数的要求
    GameObject* Create3DObject(const std::string& name, std::shared_ptr<Mesh> mesh, Args&&... args)
    {
        auto material = std::make_shared<MaterialType>(std::forward<Args>(args)...);

        std::unique_ptr<GameObject> go = std::make_unique<GameObject>(name);
        MeshRenderer* meshRenderer = go->AddComponent<MeshRenderer>(mesh, material);
        m_MeshRenderers.push_back(meshRenderer);
        GameObject* rawPtr = go.get();
        m_GameObjects.push_back(std::move(go));
        return rawPtr;
    }

    /// @brief 创建一个方向光物体
    GameObject* CreateDirectionalLight(const std::string& name = "DirectionalLight", glm::vec4 color = glm::vec4(1.0f), float intensity = 1.0f)
    {
        return CreateLight(name, LightType::Directional, color, intensity);
    }

    /// @brief 创建一个点光源物体
    GameObject* CreatePointLight(const std::string& name = "PointLight", glm::vec4 color = glm::vec4(1.0f), float intensity = 1.0f)
    {
        return CreateLight(name, LightType::Point, color, intensity);
    }

    /// @brief 创建一个通用光源物体
    GameObject* CreateLight(const std::string& name = "Light", LightType type = LightType::Directional, glm::vec4 color = glm::vec4(1.0f), float intensity = 1.0f)
    {
        std::unique_ptr<GameObject> light = std::make_unique<GameObject>(name);
        LightComponent* lightComponent = light->AddComponent<LightComponent>(type, color, intensity);
        GameObject* rawPtr = light.get();
        m_GameObjects.push_back(std::move(light));
        m_Lights.push_back(lightComponent);
        return rawPtr;
    }

    /// @brief 获取所有光源组件
    const std::vector<LightComponent*>& GetLights() const { return m_Lights; }

    /// @brief 加载外部模型：为每个子网格创建一个子 GameObject
    /// @param filePath 模型文件路径
    /// @param name 父物体名（留空则用模型名）
    /// @return 父物体指针（失败返回 nullptr）
    //加载模型到场景
    GameObject* LoadModel(const std::string& filePath, const std::string& name = "")
    {
        std::shared_ptr<Model> model = std::make_shared<Model>();

        if (!model->Load(filePath))
        {
            std::cerr << "Failed to load model : " << filePath << std::endl;
            return nullptr;
        }

        //创建父物体
        std::string modelName = name.empty() ? model->GetName() : name;
        GameObject* parent = CreateGameObject(modelName);

        //为每个子网格创建GO
        for (const ModelMesh& modelMesh : model->GetMeshes())
        {
            GameObject* child = CreateGameObject(modelMesh.name);
            child->GetTransform().SetPosition(glm::vec3(0.0f));
            
            child->SetParent(parent);

            MeshRenderer* renderer = child->AddComponent<MeshRenderer>(modelMesh.mesh, modelMesh.material);
            m_MeshRenderers.push_back(renderer);
        }
        
        return parent;
    }

private:
    std::vector<std::unique_ptr<GameObject>> m_GameObjects;   ///< 场景所有物体
    
    std::vector<MeshRenderer*> m_MeshRenderers;   ///< 所有 MeshRenderer（方便统一渲染）

    std::vector<LightComponent*> m_Lights;         ///< 所有光源

    std::vector<GameObject*> m_PendingDestroy;     ///< 延迟销毁队列

    /// @brief 帧末处理销毁队列
    //帧末处理销毁队列
    void ProcessPendingDestroy()
    {
        if (m_PendingDestroy.empty()) return;
        for (GameObject* gameObject : m_PendingDestroy)
        {
            DestroyGameObjectImmediate(&gameObject->GetTransform());
        }
        m_PendingDestroy.clear();

        //暂时先做暴力重建
        m_MeshRenderers.clear();
        m_Lights.clear();

        for (const std::unique_ptr<GameObject>& obj : m_GameObjects)
        {
            if (MeshRenderer* mr = obj->GetComponent<MeshRenderer>())
                m_MeshRenderers.push_back(mr);
            if (LightComponent* lc = obj->GetComponent<LightComponent>())
                m_Lights.push_back(lc);
        }
    }

    /// @brief 立即销毁一个 GameObject（包含父子层级）
    /// @param gameObjectTransform 要销毁物体的 Transform
    //立即销毁游戏物体(包括父子层级)
    void DestroyGameObjectImmediate(Transform* gameObjectTransform)
    {
        if (!gameObjectTransform) return;
        
        GameObject* gameObject = gameObjectTransform->GetOwner();

        //若子物体先于父入队,此时对父物体来说子物体可能已在之前的递归中被释放
        auto it = std::find_if(m_GameObjects.begin(), m_GameObjects.end(),
            [gameObject](const std::unique_ptr<GameObject>& obj) { return obj.get() == gameObject; });  
        if (it == m_GameObjects.end()) return;
        
        //递归销毁子物体
        std::vector<Transform*> children = gameObjectTransform->GetChildren();
        for (Transform* child : children)
        {
            DestroyGameObjectImmediate(child);
        }

        gameObject->SetParent(nullptr); //解除父子关系,避免父物体被销毁时对子物体的访问
        m_GameObjects.erase(it); //从场景中移除,unique_ptr引用计数归0会自动释放内存
    }
};