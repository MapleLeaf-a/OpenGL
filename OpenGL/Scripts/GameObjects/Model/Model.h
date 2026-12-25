/// @file Model.h
/// @brief Assimp 模型加载器：将模型文件解析为 ModelMesh（Mesh + Material）列表。

#pragma once

#include <string>
#include <memory>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include "Mesh.h"
#include "Material.h"

/// @brief 模型中的一个子网格（名字 + Mesh + Material）
struct ModelMesh
{
    std::string name; ///< 子网格名（一个模型文件通常包含多个命名物体）
    std::shared_ptr<Mesh> mesh;     ///< 网格数据
    std::shared_ptr<Material> material; ///< 该子网格使用的材质
};

/// @brief 模型：持有加载后的子网格与材质。
class Model
{
public:
    Model() = default;

    /// @brief 加载模型文件
    /// @param filePath 模型路径（支持 glTF/OBJ/FBX 等）
    /// @return 成功返回 true
    //加载模型
    bool Load(const std::string& filePath);

    /// @brief 获取所有子网格
    //获取所有子网格
    const std::vector<ModelMesh>& GetMeshes() const { return m_Meshes; }
    
    /// @brief 获取模型名称
    //获取模型名称
    const std::string& GetName() const { return m_Name; }

private:
    /// @brief 递归遍历节点树
    //递归处理节点
    void ProcessNode(aiNode* node, const aiScene* scene);

    /// @brief 将 aiMesh 转换为 ModelMesh
    ModelMesh ProcessMesh(aiMesh* mesh, const aiScene* scene);

    /// @brief 将 aiMaterial 转换为 Material
    std::shared_ptr<Material> ProcessMaterial(aiMaterial* aiMat, const aiScene* scene);

    std::string m_Name;   ///< 模型名称

    std::string m_ModelDirectory;  ///< 模型所在目录（用于拼接贴图相对路径）

    std::vector<ModelMesh> m_Meshes;   ///< 所有子网格

    std::vector<std::shared_ptr<Material>> m_Materials;   ///< 所有材质
};