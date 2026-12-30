/// @file Main.cpp
/// @brief 程序入口：窗口 / GL 上下文初始化、场景搭建与主循环（逻辑 Tick + 渲染 Tick）。

#include <GL/glew.h> //最先include
#include <GLFW/glfw3.h>

#include <iostream>


#include "Renderer.h"

#include "Shader.h"
#include "ComputeShader.h"
#include "VertexBufferLayout.h"
#include "Texture.h"

#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"

#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include <imgui/imgui_impl_opengl3.h>

#include "GameObject.h"
#include "Component.h"
#include "CameraComponent.h"
#include "Mesh.h"
#include "Material.h"
#include "BlinnPhongMaterial.h"
#include "MeshRenderer.h"
#include "Scene.h"
#include "LightUBO.h"
#include "FrameBuffer.h"
#include "SSAO.h"
#include "SSDO.h"
#include "SSR.h"

#include "Input.h"

#include "Time/Time.h"

#include "EditorPanel.h"
#include "DefaultDockLayout.h"

static const float EPS = 1.0f;   ///< 鼠标输入死区阈值

static const int WINDOW_WIDTH = 2560;    ///< 初始窗口宽
static const int WINDOW_HEIGHT = 1600;   ///< 初始窗口高

/// @brief 程序入口
/// @return 0 正常退出；-1 窗口创建失败；-2 glewInit 失败
int main(void)
{
    GLFWwindow* window;

    // Linux 下 GLFW 默认优先 Wayland(EGL)，但 GLEW 只支持 GLX，两者凑在一起 glewInit 会失败。
    // 显式告诉 GLFW 用 X11（会走 XWayland 中转，功能完整）。GLFW < 3.4 没有 GLFW_PLATFORM，
    // 用 #ifdef 保护一下，兼容老版本。
#if defined(__linux__) && defined(GLFW_PLATFORM) && defined(GLFW_PLATFORM_X11)
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif

    /* Initialize the library */
    if (!glfwInit())
        return -1;


    /* Create a windowed mode window and its OpenGL context */
    window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Hello World", NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    /* Make the window's context current */
    glfwMakeContextCurrent(window);

    glfwSwapInterval(1);//设置垂直同步（V-Sync，垂直同步）的函数。它的作用是：控制屏幕刷新率与帧率之间的同步关系。
    /*参数值	含义	效果
        0	关闭 V-Sync	帧率不受限制，GPU 全力渲染
        1	开启 V-Sync	帧率与屏幕刷新率同步（如 60Hz 显示器 = 60 FPS）
        > 1	延迟多帧	每 N 个屏幕刷新周期交换一次缓冲区（如 2 = 30 FPS）*/


    //移动到已创建OpenGL上下文处
    // GLEW 在 Linux / Mesa 的 core profile 下常常拿不到 glGetStringi 等入口，
    // 必须开启 experimental 模式才能用。Windows + NVIDIA 下即使不开也能工作，
    // 为跨平台起见统一打开。
    glewExperimental = GL_TRUE;
    if (GLenum err = glewInit(); err != GLEW_OK)
    {
        std::cerr << "glewInit failed: " << glewGetErrorString(err) << std::endl;
        return -2;
    }
    glGetError(); // GLEW 开启 experimental 后，首次调用常常会残留一个 GL_INVALID_ENUM，这里吞掉

    std::cout << "GL_VERSION : " << glGetString(GL_VERSION) << std::endl
              << "GLSL_VERSION : " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

{
    Input::Init(window); //初始化输入系统

    GLCall(glEnable(GL_BLEND)); //开启 OpenGL 的透明度混合（Alpha Blending）功能，让半透明物体能够正确地与背景融合显示
    GLCall(glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)); //设置混合方式, 告诉 OpenGL 如何计算混合后的颜色
    /*混合函数                                  	公式	        用途
    (GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)	src*a + dst*(1-a)	标准透明度（最常用）
    (GL_ONE, GL_ZERO)	                    src*1 + dst*0	    不透明（默认）
    (GL_SRC_ALPHA, GL_ONE)	                src*a + dst*1	    叠加发光效果
    (GL_ONE, GL_ONE)	                    src*1 + dst*1	    加性混合（火焰、光晕）
    (GL_ZERO, GL_SRC_COLOR)             	src*0 + dst*src	    正片叠底（阴影）
    (GL_ONE_MINUS_DST_COLOR, GL_ONE)	    src*(1-dst) + dst*1	屏幕混合（高光）*/

    GLCall(glEnable(GL_DEPTH_TEST)); //开启深度测试:让离摄像机近的片元遮挡远的片元,否则遮挡关系会错乱

    Scene scene;

    GameObject* mainCamera = scene.CreateCamera("MainCamera");
    mainCamera->GetTransform().SetPosition(glm::vec3(0.0f, 5.0f, -7.0f));
    mainCamera->GetTransform().SetRotation(glm::vec3(-20.0f, 180.0f, 0.0f));

    CameraComponent* cameraComp = mainCamera->GetComponent<CameraComponent>();

    GameObject* cube = scene.CreateCube<BlinnPhongMaterial>("Cube", glm::vec3(0.0f, 0.6f, 0.6f), glm::vec3(1.0f), 200);
    cube->GetTransform().SetPosition(glm::vec3(1.0f, 2.0f, 5.0f));

    GameObject* plane = scene.CreatePlane<BlinnPhongMaterial>("Plane", 20.0f, glm::vec3(0.5f, 0.5f, 0.5f), glm::vec3(1.0f), 200);
    plane->GetTransform().SetPosition(glm::vec3(0.0f, 0.0f, 0.0f));

    GameObject* sphere = scene.CreateSphere<BlinnPhongMaterial>("Sphere", 48, glm::vec3(0.8f, 0.2f, 0.2f), glm::vec3(1.0f), 200);
    sphere->GetTransform().SetPosition(glm::vec3(-4.0f, 2.0f, 0.0f));

    GameObject* kazuhaRoot = scene.CreateGameObject("KazuhaRoot");
    GameObject* kazuha = scene.LoadModel("../Resources/Models/Kazuha/KAZUHA.fbx", "Kazuha");
    kazuha->GetTransform().SetRotation(glm::vec3(-90.0f, 180.0f, 0.0f));
    kazuha->SetParent(kazuhaRoot);
    kazuhaRoot->GetTransform().SetPosition(glm::vec3(0.0f, 1.0f, 3.0f));

    GameObject* fireflyRoot = scene.CreateGameObject("FireflyRoot");
    GameObject* firefly = scene.LoadModel("../Resources/Models/Firefly/firefly.fbx", "firefly");
    firefly->GetTransform().SetRotation(glm::vec3(-90.0f, 180.0f, 0.0f));
    firefly->GetTransform().SetScale(glm::vec3(0.1f, 0.1f, 0.1f));
    firefly->SetParent(fireflyRoot);
    fireflyRoot->GetTransform().SetPosition(glm::vec3(2.0f, 2.0f, 0.0f));   

    // GameObject* Sponza = scene.LoadModel("../Resources/Models/Sponza/Sponza.obj", "Sponza");
    // Sponza->GetTransform().SetPosition(glm::vec3(0.0f, 0.0f, 0.0f));
    // Sponza->GetTransform().SetScale(glm::vec3(0.1f, 0.1f, 0.1f));

    GameObject* StarRail = scene.LoadModel("../Resources/Models/StarRail/StarRail.pmx", "StarRail");
    StarRail->GetTransform().SetPosition(glm::vec3(0.0f, 0.0f, 0.0f));
    StarRail->GetTransform().SetScale(glm::vec3(0.1f, 0.1f, 0.1f));

    FrameBuffer sceneFBO({.Width = WINDOW_WIDTH, .Height = WINDOW_WIDTH, .HasColor = true});

    //着色器相关
    std::string vertFilePath = "Shaders/BlinnPhongShaders/vert.shader";
    std::string fragFilePath = "Shaders/BlinnPhongShaders/frag.shader";
    Shader shader(vertFilePath, fragFilePath);

    
    std::string gizmoVertFilePath = "Shaders/GizmoShaders/vert.shader";
    std::string gizmoFragFilePath = "Shaders/GizmoShaders/frag.shader";
    Shader gizmoShader(gizmoVertFilePath, gizmoFragFilePath);

    Texture pointLightIcon("../Resources/Textures/Gizmos/PointLight.png");
    Texture dirLightIcon("../Resources/Textures/Gizmos/DirLight.png");

    //创建LightUBO
    LightUBO lightUBO;
    GameObject* light = scene.CreateDirectionalLight("DirectionalLight", glm::vec4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);
    light->GetTransform().SetPosition(glm::vec3(-1.0f, 5.0f, -2.0f));
    light->GetTransform().SetRotation(glm::vec3(-120.0f, 0.0f, 0.0f));

    GameObject* pointLight = scene.CreatePointLight("PointLight", glm::vec4(1.0f, 1.0f, 1.0f, 1.0f), 1.0f);
    pointLight->GetTransform().SetPosition(glm::vec3(0.0f, 5.0f, 0.0f));

    // GameObject* dirLightParent = scene.CreateGameObject();
    // dirLightParent->GetTransform().SetRotation(glm::vec3(-30.0f, 0.0f, 0.0f));
    // light->SetParent(dirLightParent);

    // GameObject* pointLightParent = scene.CreateGameObject();
    // pointLightParent->GetTransform().SetPosition(glm::vec3(0.0f, 5.0f, 7.0f));
    // pointLight->SetParent(pointLightParent);

    ShadowMap shadowMap;

    std::string shadowVertFilePath = "Shaders/ShadowShaders/shadow_vert.shader";
    std::string shadowFragFilePath = "Shaders/ShadowShaders/shadow_frag.shader";
    Shader shadowShader(shadowVertFilePath, shadowFragFilePath);


    SSAO ssao;

    std::string ssaoCompFilePath = "Shaders/PostProcessing/SSAOShaders/ssao_comp.shader";
    ComputeShader ssaoShader(ssaoCompFilePath);

    std::string ssaoBlurCompFilePath = "Shaders/PostProcessing/SSAOShaders/ssao_blur_comp.shader";
    ComputeShader ssaoBlurShader(ssaoBlurCompFilePath);

    SSDO ssdo;

    std::string ssdoCompFilePath = "Shaders/PostProcessing/SSDOShaders/ssdo_comp.shader";
    ComputeShader ssdoShader(ssdoCompFilePath);

    std::string ssdoBlurCompFilePath = "Shaders/PostProcessing/SSDOShaders/ssdo_blur_comp.shader";
    ComputeShader ssdoBlurShader(ssdoBlurCompFilePath);

    SSR ssr;
    std::string ssrCompFilePath = "Shaders/PostProcessing/SSRShaders/ssr_comp.shader";
    ComputeShader ssrShader(ssrCompFilePath);

    Renderer renderer;


    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    io.Fonts->AddFontDefault(); //主字体用默认的
    ImFontConfig mergeCfg;
    mergeCfg.MergeMode = true; //合并进上一个字体源
    mergeCfg.FontNo = 0;
    mergeCfg.Flags |= ImFontFlags_NoLoadError; //文件找不到时返回 nullptr 而不是直接断言崩掉
    io.Fonts->AddFontFromFileTTF("../Resources/Fonts/DROID SANS FALLBACK.TTF", 0.0f, &mergeCfg); //参数二传字体大小，0.0f表示沿用主字体的参考尺寸


    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui::StyleColorsDark();
    ImGui_ImplOpenGL3_Init();

    Transform& camTransform = mainCamera->GetTransform();

    float lastX = camTransform.GetEulerAngles().x;
    float lastY = camTransform.GetEulerAngles().y;
    float lastZ = camTransform.GetEulerAngles().z;
    float x = lastX;
    float y = lastY;
    float z = lastZ;
    
    float camSpeed = 5.0f; //摄像机移动速度

    /* Loop until the user closes the window */
    while (!glfwWindowShouldClose(window))
    {
        ///=======================逻辑Tick=========================

        //更新输入状态
        Input::Update(); 

        //更新时间
        Time::Update();

        //更新场景
        scene.OnUpdate(Time::DeltaTime());

        kazuhaRoot->GetTransform().LookAt(camTransform);
        cube->GetTransform().LookAt(camTransform);

        {
            if (Input::GetMouseButton(MouseButton::Right))
            {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); //按住右键隐藏光标
                
                if (Input::GetKey(KeyCode::W))
                {
                    camTransform.Translate(camTransform.GetWorldForward() * camSpeed * Time::DeltaTime());
                }
                if (Input::GetKey(KeyCode::S))
                {
                    camTransform.Translate(-camTransform.GetWorldForward() * camSpeed * Time::DeltaTime());
                }
                if (Input::GetKey(KeyCode::A))
                {
                    camTransform.Translate(-camTransform.GetWorldRight() * camSpeed * Time::DeltaTime());
                }
                if (Input::GetKey(KeyCode::D))
                {
                    camTransform.Translate(camTransform.GetWorldRight() * camSpeed * Time::DeltaTime());
                }

                glm::vec2 delta = Input::GetMouseDelta();
                float mouseSensitivity = 0.01f; //鼠标灵敏度

                //水平时绕世界y旋转
                if (std::abs(delta.x) > EPS)
                {
                    camTransform.Rotate(glm::vec3(0, 1, 0) * -delta.x * mouseSensitivity);
                }
                //垂直时绕本地right旋转
                if (std::abs(delta.y) > EPS)
                {
                    camTransform.Rotate(camTransform.GetWorldRight() * -delta.y * mouseSensitivity);
                }
                if (Input::GetKeyDown(KeyCode::Shift))
                {
                    camSpeed *= 2;
                }
            }
            else
            {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL); //松开右键显示光标
                camSpeed = 5.0f;
            }
        }


        ///=======================渲染Tick=========================

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        /// @name 编辑器 DockSpace
        /// @{
        //纯哈希,不依赖上下文.是为了下面的几个函数指向同一块区域
        static const ImGuiID editorDockSpaceID = ImHashStr("EditorDockSpace");
        //只在从未有过预设时构建一次(首次运行 / 删过 ini / 换过 id)
        if (ImGui::DockBuilderGetNode(editorDockSpaceID) == nullptr)
        {
            DefaultDockLayout::BuildDefaultDockLayout(editorDockSpaceID);
        }
        ImGui::DockSpaceOverViewport(editorDockSpaceID, ImGui::GetMainViewport());

        EditorPanel::DrawHierarchy(scene);
        EditorPanel::DrawInspector(scene);
        EditorPanel::DrawStats(scene);
        EditorPanel::DrawPastProcessingDebugPanel(ssao, ssdo);
        /// @}

        //imgui scene开始
        ImGui::Begin("Scene");
        //在绑定之前resize,否则绑定过程中resize会导致白渲染了
        ImVec2 avail = ImGui::GetContentRegionAvail(); //获取当前窗口/面板中，从当前位置到边缘还剩多少可用空间（宽和高）,返回一个 ImVec2，代表当前光标位置到面板右下角的剩余空间
        sceneFBO.Resize((int)avail.x, (int)avail.y); //跟随面板大小
        cameraComp->SetAspectRatio(avail.x/avail.y); //设置相机的AspectRatio
        //绑定场景FBO
        sceneFBO.Bind();

        glClearColor(0.5f, 0.8f, 0.9f, 1.0f); //设置默认颜色
        ///* Render here */
        //glClear(GL_COLOR_BUFFER_BIT);
        // renderer.Clear();

        //渲染深度Pass
        renderer.RenderShadowPass(scene, light, shadowMap, shadowShader);

        //主渲染Pass
        shader.Bind();
            

        glm::mat4 proj = cameraComp->GetProjectionMatrix();
        glm::mat4 view = cameraComp->GetViewMatrix();
        shader.SetUniformMat4f("u_View", view);
        shader.SetUniformMat4f("u_Projection", proj);

        shader.SetUniform3f("u_ViewPos", camTransform.GetPosition());

        //绑定shadowmap到2号纹理槽
        shadowMap.BindForReading(2);
        shader.SetUniform1i("u_ShadowMap", 2);
        shader.SetUniformMat4f("u_LightVP", light->GetComponent<LightComponent>()->GetLightVPMatrix());

        //主Pass渲染,启用材质
        renderer.RenderAllMeshRenderers(scene, shader, true);
        renderer.RenderAllLights(scene, lightUBO);

        renderer.RenderLightGizmos(scene, cameraComp, gizmoShader, &pointLightIcon, &dirLightIcon);

        
        //解绑场景FBO
        sceneFBO.Unbind();

        renderer.RenderSSRPass(sceneFBO, ssr, ssrShader, *cameraComp);
        ImGui::Image((ImTextureID)(intptr_t)ssr.GetSSRTexture(), avail, ImVec2(0, 1), ImVec2(1, 0)); 

        // switch(EditorPanel::debugMode)
        // {
        //     //不含任何后处理
        //     case PostProcessingDebugModeEnum::Scene_without_PostProcessing:
        //         ImGui::Image((ImTextureID)(intptr_t)sceneFBO.GetColorTexture(), avail, ImVec2(0, 1), ImVec2(1, 0));    
        //     break;
        //     //只输出法线图
        //     case PostProcessingDebugModeEnum::Normal:
        //         //shader内会在构建完法线写完后就直接提前返回
        //         renderer.RenderSSAOPass(sceneFBO, ssao, ssaoShader, *cameraComp);
        //         ImGui::Image((ImTextureID)(intptr_t)ssao.GetAOTexture(), avail, ImVec2(0, 1), ImVec2(1, 0)); 
        //     break;
        //     //只输出SSAO的AO图
        //     case PostProcessingDebugModeEnum::SSAO:
        //         renderer.RenderSSAOPass(sceneFBO, ssao, ssaoShader, *cameraComp);
        //         renderer.RenderSSAOBlurPass(sceneFBO, ssao, ssaoBlurShader);
        //         ImGui::Image((ImTextureID)(intptr_t)ssao.GetBlurTexture(), avail, ImVec2(0, 1), ImVec2(1, 0)); 
        //     break;
        //     //输出带SSAO后处理的场景图
        //     case PostProcessingDebugModeEnum::Scene_with_SSAO_on:
        //         renderer.RenderSSAOPass(sceneFBO, ssao, ssaoShader, *cameraComp);
        //         renderer.RenderSSAOBlurPass(sceneFBO, ssao, ssaoBlurShader);
        //         ImGui::Image((ImTextureID)(intptr_t)ssao.GetBlurTexture(), avail, ImVec2(0, 1), ImVec2(1, 0)); 
        //     break;
        //     //只输出SSDO图
        //     case PostProcessingDebugModeEnum::SSDO:
        //         renderer.RenderSSDOPass(sceneFBO, ssdo, ssdoShader, *cameraComp);
        //         renderer.RenderSSDOBlurPass(sceneFBO, ssdo, ssdoBlurShader);
        //         ImGui::Image((ImTextureID)(intptr_t)ssdo.GetBlurTexture(), avail, ImVec2(0, 1), ImVec2(1, 0));  
        //     break;
        //     //输出带SSDO后处理的场景图
        //     case PostProcessingDebugModeEnum::Scene_with_SSDO_on:
        //         renderer.RenderSSDOPass(sceneFBO, ssdo, ssdoShader, *cameraComp);
        //         renderer.RenderSSDOBlurPass(sceneFBO, ssdo, ssdoBlurShader);
        //         ImGui::Image((ImTextureID)(intptr_t)ssdo.GetBlurTexture(), avail, ImVec2(0, 1), ImVec2(1, 0)); 
        //     break;
        // }
        ImGui::End(); //imgui scene结束

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        /* Swap front and back buffers */
        glfwSwapBuffers(window);

        /* Poll for and process events */
        glfwPollEvents();
    }
} //必须加这个作用域，否则在调用glfwTerminate之后就没有了OpenGL上下文，对vb和ib的析构会失败
    


    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    
    glfwDestroyWindow(window);
    glfwTerminate();  

    return 0;
}