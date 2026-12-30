/// @file Renderer.h
/// @brief 渲染器：各渲染 Pass 的编排 + GLCall 调试宏。

#pragma once

#include <GL/glew.h>
#include <memory>

#include "VertexArray.h"
#include "IndexBuffer.h"
#include "Shader.h"
#include "ComputeShader.h"
#include "Texture.h" //显式包含:让 Texture 在 Renderer.h 中即为完整类型,避免 IntelliSense 误判为不完整类型
#include "ShadowMap.h"
#include "SSAO.h"
#include "SSDO.h"
#include "SSR.h"

// 前向声明:这些类型在 Renderer 中仅用作引用/指针参数或智能指针成员,无需完整定义
// (完整定义由 .cpp 里 include 对应头文件提供,避免头文件循环依赖)
class Scene;
class LightUBO;
class CameraComponent;
class LightComponent;
class Mesh;
class GameObject;

//调用GLCall以更好地调试opengl代码
#if defined(_MSC_VER)
    #define DEBUG_BREAK() __debugbreak()         //MSVC 编译器内置
#elif defined(__GNUC__) || defined(__clang__)
    #define DEBUG_BREAK() __builtin_trap()        //GCC / Clang
#else
    #include <cstdlib>
    #define DEBUG_BREAK() std::abort()
#endif
#define ASSERT(x) if (!(x)) DEBUG_BREAK() //断言(Assertion),如果x为假（false/0）,触发中断
#define GLCall(x) GLClearError();\
    x;\
    ASSERT(GLPrintError(#x, __FILE__, __LINE__))
//反斜杠（\）是 C/C++ 预处理器的续行符，用于告诉预处理器："下一行也是这个宏定义的一部分"。

/// @brief 清空 OpenGL 错误队列
void GLClearError();
/// @brief 读取并打印 OpenGL 错误；有错误返回 false
/// @param function 出错的 GL 调用文本
/// @param file 源文件名
/// @param line 行号
/// @return true = 无错误，false = 有错误
bool GLPrintError(const char* function, const char* file, int line);

/// @brief 渲染器：统一编排各渲染 Pass（阴影 / 主渲染 / 灯符 / SSAO / 模糊）。
class Renderer
{
public:
	Renderer();
	~Renderer();

	/// @brief 清除颜色 + 深度缓冲
	void Clear() const;
	/// @brief 绑定 VAO/着色器并绘制单个网格
	void Draw(const VertexArray& va, const IndexBuffer& ib, const Shader& shader) const;

	/// @brief 渲染场景中所有 MeshRenderer
	/// @param scene 场景
	/// @param shader 使用的图形着色器
	/// @param enableMaterial 是否调用材质 Apply（阴影 Pass 为 false）
	//渲染所有网格，参数三为是否启用材质
	void RenderAllMeshRenderers(const Scene& scene, Shader& shader, bool enableMaterial) const;

	/// @brief 将所有光源数据上传到 LightUBO
	//渲染所有光源
	void RenderAllLights(const Scene& scene, LightUBO& lightUBO) const;

	/// @brief 绘制光源图标（Billboard）
	/// @param camera 当前相机（提供视图/投影矩阵与朝向）
	/// @param gizmoShader 图标着色器
	/// @param pointLightIconTexture 点光源图标纹理
	/// @param dirLightIconTexture 方向光图标纹理
	//添加一个渲染Pass以给灯光处加一个标记
	void RenderLightGizmos(const Scene& scene, CameraComponent* camera, Shader& gizmoShader, const Texture* pointLightIconTexture = nullptr, const Texture* dirLightIconTexture = nullptr);

	/// @brief 阴影深度 Pass：从光源视角渲染深度到 ShadowMap
	//渲染深度Pass
	void RenderShadowPass(const Scene& scene, GameObject* light, ShadowMap& shadowMap, Shader& shadowShader);

	/// @brief SSAO Pass（Compute Shader）：从深度图算 AO
	/// @param sceneFBO 已渲染完成的场景 FBO（需已 Unbind）
	/// @param ssao SSAO 资源与参数
	/// @param ssaoShader SSAO 计算着色器
	/// @param camera 提供投影矩阵
	//渲染后处理SSAO Pass
	void RenderSSAOPass(const FrameBuffer& sceneFBO, SSAO& ssao, ComputeShader& ssaoShader, CameraComponent& camera);

	/// @brief SSAO 模糊 + 合成 Pass（Compute Shader）
	/// @param sceneFBO 场景 FBO（提供颜色）
	/// @param ssao SSAO 资源与参数
	/// @param ssaoBlurShader 模糊计算着色器
	//渲染模糊SSAO Pass
	void RenderSSAOBlurPass(const FrameBuffer& sceneFBO, SSAO& ssao, ComputeShader& ssaoBlurShader);

	/// @brief SSDO Pass（Compute Shader）
	/// @param sceneFBO 已渲染完成的场景 FBO（需已 Unbind）
	/// @param ssdo SSDO 资源与参数
	/// @param ssdoShader SSDO 计算着色器
	/// @param camera 提供投影矩阵
	//渲染后处理SSDO Pass
	void RenderSSDOPass(const FrameBuffer& sceneFBO, SSDO& ssdo, ComputeShader& ssdoShader, CameraComponent& camera);

	/// @brief SSDO 模糊 + 合成 Pass（Compute Shader）
	/// @param sceneFBO 场景 FBO（提供颜色）
	/// @param ssdo SSDO 资源与参数
	/// @param ssdoBlurShader 模糊计算着色器
	//渲染模糊SSDO Pass
	void RenderSSDOBlurPass(const FrameBuffer& sceneFBO, SSDO& ssdo, ComputeShader& ssdoBlurShader);
	
	/// @brief SSR Pass
	/// @param sceneFBO 场景FBO
	/// @param ssr ssr资源与参数
	/// @param ssrShader SSR计算着色器
	/// @param camera 提供投影矩阵
	void RenderSSRPass(const FrameBuffer& sceneFBO, SSR& ssr, ComputeShader& ssrShader, CameraComponent &camera);

private:

	/// 用于承载 gizmo 图标的四边形 Mesh
    std::shared_ptr<Mesh> m_GizmoQuadMesh;
};
