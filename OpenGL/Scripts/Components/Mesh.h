/// @file Mesh.h
/// @brief 网格（顶点 / 索引数据）封装与程序化工厂方法。

// Mesh.hpp
#pragma once
#include <vector>
#include <memory>
#include "VertexArray.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "VertexBufferLayout.h"
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"

/// @brief 单个顶点的数据布局（位置 / 法线 / 纹理坐标）
struct Vertex {
    glm::vec3 position;   ///< 顶点位置
    glm::vec3 normal;     ///< 顶点法线
    glm::vec2 texCoord;   ///< 纹理坐标
};

/// @brief 网格：持有 VAO/VBO/IBO，并提供程序化生成静态工厂。
class Mesh {
public:
    /// @brief 由顶点 / 索引数组创建网格
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    ~Mesh() = default;

    /// @brief 禁止拷贝，允许移动
    //禁止拷贝，允许移动
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept = default;
    Mesh& operator=(Mesh&& other) noexcept = default;

    /// @brief 绘制本网格
    /// @param shader 已绑定的着色器
    /// @param renderer 渲染器（提供 draw call）
    //绘制,要求有shader资源和renderer渲染器
    void Draw(const Shader& shader, const Renderer& renderer) const;

    /// @brief 获取顶点数
    //获取数据
    size_t GetVertexCount() const { return m_VertexCount; }
    /// @brief 获取索引数
    size_t GetIndexCount() const { return m_IndexCount; }

    /// @brief 程序化生成一个立方体
    // ---- 静态工厂方法 ----
    static std::shared_ptr<Mesh> CreateCube();
    /// @brief 程序化生成 XZ 平面（朝 +Y）
    static std::shared_ptr<Mesh> CreatePlane_XZ(float size = 5.0f);
    /// @brief 程序化生成 XY 平面（朝 +Z）
    static std::shared_ptr<Mesh> CreatePlane_XY(float size = 5.0f);
    /// @brief 程序化生成 UV 球
    static std::shared_ptr<Mesh> CreateSphere(int segments = 24);

private:
    /// @brief 创建并绑定 VAO/VBO/IBO
    void SetupMesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);

    std::unique_ptr<VertexArray> m_VertexArray;   ///< VAO
    std::unique_ptr<VertexBuffer> m_VertexBuffer; ///< VBO
    std::unique_ptr<IndexBuffer> m_IndexBuffer;   ///< IBO
    size_t m_VertexCount = 0;                     ///< 顶点数
    size_t m_IndexCount = 0;                      ///< 索引数
};