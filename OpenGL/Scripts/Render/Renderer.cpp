/// @file Renderer.cpp
/// @brief Renderer 与 GLCall 调试宏的实现。

#include "Renderer.h"
#include <iostream>

#include "MeshRenderer.h"
#include "Scene.h"

/// @brief 清空 OpenGL 错误队列。
/// @details OpenGL 错误是异步上报的，需循环 glGetError 直到无错误。
void GLClearError()
{
    while (glGetError() != GL_NO_ERROR);
    /*OpenGL 采用异步错误处理机制：
    错误不会立即抛出，而是存储在错误队列中
    调用 glGetError() 会弹出队列中的一个错误
    如果有多个错误，需要多次调用才能清空队列*/
}

/// @brief 打印错误。
/// @return 无错误返回 true，有错误打印后返回 false
bool GLPrintError(const char* function, const char* file, int line)
{
    while (GLenum error = glGetError())
    {
        std::cout << "[OpenGL Error Occurred!] (" << error << ")：" << function << " " << file << " line:" << line << std::endl;
        return false;
    }
    return true;
}


/// @brief 构造：创建供 gizmo 图标使用的四边形网格（±0.5）。
Renderer::Renderer()
{
    m_GizmoQuadMesh = Mesh::CreatePlane_XY(1.0f);
}

Renderer::~Renderer()
{
}

/// @brief 清除颜色 + 深度缓冲。
void Renderer::Clear() const
{
    //同时清除颜色缓冲和深度缓冲:若不清理深度,上一帧的深度值会残留,导致新帧遮挡关系错乱
    GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));
}

/// @brief 一次 DrawCall：绑定 VAO/着色器并 glDrawElements。
//DrawCall
void Renderer::Draw(const VertexArray& va, const IndexBuffer& ib, const Shader& shader) const
{
    va.Bind();
    shader.Bind();

    GLCall(glDrawElements(GL_TRIANGLES, ib.GetCount(), GL_UNSIGNED_INT, nullptr));
}

/// @brief 遍历场景中所有 MeshRenderer 并逐个渲染。
void Renderer::RenderAllMeshRenderers(const Scene& scene, Shader& shader,  bool enableMaterial) const
{
    std::vector<MeshRenderer*> meshRenderers = scene.GetMeshRenderers();
    for (const MeshRenderer* meshRenderer: meshRenderers)
    {
        meshRenderer->Render(shader, *this, enableMaterial);
    }
}

/// @brief 收集所有光源并一次上传到 UBO。
void Renderer::RenderAllLights(const Scene& scene, LightUBO& lightUBO) const
{
    std::vector<LightComponent*> m_Lights = scene.GetLights();

    if (m_Lights.empty()) return;

    std::vector<LightData> lights;

    for (auto& i : m_Lights)
    {
        lights.push_back(i->GetLightData());
    }

    lightUBO.Update(lights);
}

/// @brief 绘制光源图标（Billboard），传入的光源图标纹理二选一即可。
void Renderer::RenderLightGizmos(const Scene& scene, CameraComponent* camera, Shader& gizmoShader, const Texture* pointLightIconTexture, const Texture* dirLightIconTexture)
{
    std::vector<LightComponent*> m_Lights = scene.GetLights();

    if (m_Lights.empty()) return;

    if (pointLightIconTexture == nullptr && dirLightIconTexture == nullptr) return;

    //设置绑定shader
    gizmoShader.Bind();
    gizmoShader.SetUniformMat4f("u_View", camera->GetViewMatrix());
    gizmoShader.SetUniformMat4f("u_Projection", camera->GetProjectionMatrix());

    //设置渲染状态
    glEnable(GL_BLEND); //开启透明度混合
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); //设置混合方式
    glDisable(GL_DEPTH_TEST); //不写入深度测试

    for (int i = 0; i < m_Lights.size(); i++)
    {
        const LightComponent* light = m_Lights[i];

        LightType type = light->GetLightType();
        switch (type)
        {
            case LightType::Directional:
                if (dirLightIconTexture != nullptr)
                {
                    dirLightIconTexture->Bind(1); //和主渲染的贴图插槽区分开
                    gizmoShader.SetUniform1i("u_IconTexture", 1);
                }
                break;
            case LightType::Point:
                if (pointLightIconTexture != nullptr)
                {
                    pointLightIconTexture->Bind(1); 
                    gizmoShader.SetUniform1i("u_IconTexture", 1);
                }
                break;

            default:
                break;
        }

        //获取光源位置
        glm::vec3 lightPos = light->GetTransform()->GetWorldPosition();

        //Billboarding(公告牌技术)矩阵计算
        glm::mat4 model = glm::mat4(1.0f);

        model = glm::translate(model, lightPos);

        //让四边形始终朝向相机的-forward方向
        glm::vec3 lookDir = glm::normalize(-camera->GetTransform()->GetForward());
        glm::vec3 right = glm::normalize(glm::cross(lookDir, glm::vec3(0, 1, 0))); //通过叉乘lookDir和世界坐标的Up(0,1,0)得到right
        glm::vec3 up = glm::normalize(glm::cross(right, lookDir));

        glm::mat4 rotMatrix = glm::mat4(1.0f);
        rotMatrix[0] = glm::vec4(right, 0.0f);
        rotMatrix[1] = glm::vec4(up, 0.0f);
        rotMatrix[2] = glm::vec4(-lookDir, 0.0f);
        //列主序的旋转矩阵

        model = model * rotMatrix;
        model = glm::scale(model, glm::vec3(0.5f)); // 图标大小  

        gizmoShader.SetUniformMat4f("u_Model", model);

        m_GizmoQuadMesh->Draw(gizmoShader, *this);
    }

    //恢复状态
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
}

/// @brief 阴影深度 Pass：从光源视角把场景深度渲染到 ShadowMap。
void Renderer::RenderShadowPass(const Scene& scene, GameObject* light, ShadowMap& shadowMap, Shader& shadowShader)
{
    LightComponent* lightComp;
    if ((!light) || (lightComp = light->GetComponent<LightComponent>()) == nullptr) return;

    //绑定FBO
    shadowMap.BindForWriting();

    //绑定Shader
    shadowShader.Bind();

    //设置光源的VP矩阵
    shadowShader.SetUniformMat4f("u_LightView", lightComp->GetLightViewMatrix());
    shadowShader.SetUniformMat4f("u_LightProj", lightComp->GetLightProjMatrix());

    //从光源视角渲染所有MeshRenderer,且不启用材质
    RenderAllMeshRenderers(scene, shadowShader, false);

    //深度渲染完成，解绑
    shadowMap.UnbindForWriting();
}

/// @brief SSAO Pass（Compute Shader）：从深度图算 AO 写入 AO 纹理。
void Renderer::RenderSSAOPass(const FrameBuffer& sceneFBO, SSAO& ssao, ComputeShader& ssaoShader, CameraComponent& camera)
{
    const int width = sceneFBO.GetWidth();
    const int height = sceneFBO.GetHeight();
    ssao.ResizeAO(width, height); //设置ssao的FBO大小，让AO纹理尺寸和场景一致

    //将AO纹理绑定到 图像 的0号槽位(被写入的)
    glBindImageTexture(0, ssao.GetAOTexture(),
                       0, GL_FALSE, 0, 
                       GL_WRITE_ONLY, GL_RGBA8);
    
    //绑定sceneFBO的深度纹理到 采样器 的0号槽位(不会和图像读写冲突的，因为他们分属不同的寄存器)
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneFBO.GetDepthTexture());
    // glActiveTexture(GL_TEXTURE1);
    // glBindTexture(GL_TEXTURE_2D, sceneFBO.GetColorTexture());

    ssaoShader.Bind();
    ssaoShader.SetUniform1i("u_Depth", 0);
    // ssaoShader.SetUniform1i("u_Color", 1);

    ssaoShader.SetUniformMat4f("u_InvProj", glm::inverse(camera.GetProjectionMatrix()));
    
    ssaoShader.SetUniformMat4f("u_Proj", camera.GetProjectionMatrix());
    ssaoShader.SetUniform1f("u_Radius", ssao.Radius);
    ssaoShader.SetUniform1f("u_Bias", ssao.Bias);
    ssaoShader.SetUniform1i("u_DebugMode", (int)ssao.DebugMode);
    ssaoShader.SetUniform1i("u_SampleCount", ssao.SampleCount);

    constexpr unsigned int workGroupSize_x = 16;
    constexpr unsigned int workGroupSize_y = 16;
    ssaoShader.Dispatch((width + workGroupSize_x - 1) / workGroupSize_x, //向上取整width/workGroupSize
                        (height + workGroupSize_y - 1) / workGroupSize_y, 1);

    //加屏障
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT |
                    GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
}

/// @brief SSAO 模糊 + 合成 Pass（Compute Shader）：模糊 AO 并乘到场景颜色上。
void Renderer::RenderSSAOBlurPass(const FrameBuffer& sceneFBO, SSAO& ssao, ComputeShader &ssaoBlurShader)
{
    const int width = sceneFBO.GetWidth();
    const int height = sceneFBO.GetHeight();
    ssao.ResizeBlur(width, height);

    //将Blur纹理绑定到 图像 的0号槽位(被写入的)
    glBindImageTexture(0, ssao.GetBlurTexture(), 0, GL_FALSE, 0, 
                       GL_WRITE_ONLY, GL_RGBA8);

    //绑定AO图到 采样器 的0号槽位
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, ssao.GetAOTexture());
    //绑定sceneFBO的颜色纹理到 采样器 的1号槽位
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, sceneFBO.GetColorTexture());

    ssaoBlurShader.Bind();
    
    ssaoBlurShader.SetUniform1i("u_SSAO", 0);
    ssaoBlurShader.SetUniform1i("u_Color", 1);
    ssaoBlurShader.SetUniform1i("u_BlurRadius", ssao.BlurRadius);
    ssaoBlurShader.SetUniform1i("u_DebugMode", (int)ssao.DebugMode);

    constexpr unsigned int workGroupSize_x = 16;
    constexpr unsigned int workGroupSize_y = 16;
    ssaoBlurShader.Dispatch((width + workGroupSize_x - 1) / workGroupSize_x, //向上取整width/workGroupSize
                        (height + workGroupSize_y - 1) / workGroupSize_y, 1);

    //加屏障
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT |
                    GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
}

/// @brief SSDO Pass 
void Renderer::RenderSSDOPass(const FrameBuffer &sceneFBO, SSDO &ssdo, ComputeShader &ssdoShader, CameraComponent &camera)
{
    const int width = sceneFBO.GetWidth();
    const int height = sceneFBO.GetHeight();
    ssdo.ResizeAO(width, height); //设置ssao的FBO大小，让AO纹理尺寸和场景一致

    //将AO纹理绑定到 图像 的0号槽位(被写入的)
    glBindImageTexture(0, ssdo.GetAOTexture(),
                       0, GL_FALSE, 0, 
                       GL_WRITE_ONLY, GL_RGBA16F);
    
    //绑定sceneFBO的深度纹理到 采样器 的0号槽位(不会和图像读写冲突的，因为他们分属不同的寄存器)
    //颜色纹理绑到1槽位
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneFBO.GetDepthTexture());
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, sceneFBO.GetColorTexture());

    ssdoShader.Bind();
    ssdoShader.SetUniform1i("u_Depth", 0);
    ssdoShader.SetUniform1i("u_Color", 1);

    ssdoShader.SetUniformMat4f("u_InvProj", glm::inverse(camera.GetProjectionMatrix()));
    
    ssdoShader.SetUniformMat4f("u_Proj", camera.GetProjectionMatrix());
    ssdoShader.SetUniform1f("u_Radius", ssdo.Radius);
    ssdoShader.SetUniform1f("u_Bias", ssdo.Bias);
    ssdoShader.SetUniform1i("u_DebugMode", (int)ssdo.DebugMode);
    ssdoShader.SetUniform1i("u_SampleCount", ssdo.SampleCount);

    constexpr unsigned int workGroupSize_x = 16;
    constexpr unsigned int workGroupSize_y = 16;
    ssdoShader.Dispatch((width + workGroupSize_x - 1) / workGroupSize_x, //向上取整width/workGroupSize
                        (height + workGroupSize_y - 1) / workGroupSize_y, 1);

    //加屏障
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT |
                    GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
}

void Renderer::RenderSSDOBlurPass(const FrameBuffer &sceneFBO, SSDO &ssdo, ComputeShader &ssdoBlurShader)
{
    const int width = sceneFBO.GetWidth();
    const int height = sceneFBO.GetHeight();
    ssdo.ResizeBlur(width, height);

    //将Blur纹理绑定到 图像 的0号槽位(被写入的)
    glBindImageTexture(0, ssdo.GetBlurTexture(), 0, GL_FALSE, 0, 
                       GL_WRITE_ONLY, GL_RGBA16F);

    //绑定AO图到 采样器 的0号槽位
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, ssdo.GetAOTexture());
    //绑定sceneFBO的颜色纹理到 采样器 的1号槽位
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, sceneFBO.GetColorTexture());

    ssdoBlurShader.Bind();
    
    ssdoBlurShader.SetUniform1i("u_SSDO", 0);
    ssdoBlurShader.SetUniform1i("u_Color", 1);
    ssdoBlurShader.SetUniform1i("u_BlurRadius", ssdo.BlurRadius);
    ssdoBlurShader.SetUniform1i("u_DebugMode", (int)ssdo.DebugMode);

    constexpr unsigned int workGroupSize_x = 16;
    constexpr unsigned int workGroupSize_y = 16;
    ssdoBlurShader.Dispatch((width + workGroupSize_x - 1) / workGroupSize_x, //向上取整width/workGroupSize
                        (height + workGroupSize_y - 1) / workGroupSize_y, 1);

    //加屏障
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT |
                    GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
}

void Renderer::RenderSSRPass(const FrameBuffer& sceneFBO, SSR& ssr, ComputeShader& ssrShader, CameraComponent &camera)
{
    const int width = sceneFBO.GetWidth();
    const int height = sceneFBO.GetHeight();
    ssr.Resize(width, height);

    //将AO纹理绑定到 图像 的0号槽位(被写入的)
    glBindImageTexture(0, ssr.GetSSRTexture(),
                       0, GL_FALSE, 0, 
                       GL_WRITE_ONLY, GL_RGBA16F);

    //绑定sceneFBO的深度纹理到 采样器 的0号槽位(不会和图像读写冲突的，因为他们分属不同的寄存器)
    //颜色纹理绑到1槽位
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneFBO.GetDepthTexture());
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, sceneFBO.GetColorTexture());

    ssrShader.Bind();
    ssrShader.SetUniform1i("u_Depth", 0);
    ssrShader.SetUniform1i("u_Color", 1);

    ssrShader.SetUniformMat4f("u_InvProj", glm::inverse(camera.GetProjectionMatrix()));
    ssrShader.SetUniformMat4f("u_Proj", camera.GetProjectionMatrix());

    ssrShader.SetUniform1f("u_Step", ssr.Step);
    ssrShader.SetUniform1i("u_StepCount", ssr.StepCount);
    ssrShader.SetUniform1f("u_Thickness", ssr.Thickness);
    ssrShader.SetUniform1f("u_Strength", ssr.Strength);

    ssrShader.SetUniform1i("u_DebugMode", (int)ssr.DebugMode);

    constexpr unsigned int workGroupSize_x = 16;
    constexpr unsigned int workGroupSize_y = 16;
    ssrShader.Dispatch((width + workGroupSize_x - 1) / workGroupSize_x, //向上取整width/workGroupSize
                        (height + workGroupSize_y - 1) / workGroupSize_y, 1);

    //加屏障
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT |
                    GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
}