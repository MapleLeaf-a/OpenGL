/// @file Texture.h
/// @brief 2D纹理的封装（基于stb_image加载）

#pragma once

#include <string>

/// @brief 封装一张2D纹理：从文件加载图像并上传到GPU
class Texture
{
private:
	std::string m_FilePath;          ///< 纹理文件路径
	unsigned char* m_LocalBuffer;    ///< CPU 侧图像数据（加载后由 stb_image 分配）
	unsigned int m_RendererID;       ///< OpenGL 纹理对象句柄
	int m_Width, m_Height, m_BPP;    ///< 宽、高、每像素位数 //BPP（Bits Per Pixel，每像素位数） 是指存储一个像素颜色信息所需的比特数（bit）
public:
	/// @brief 从图片文件加载并上传纹理
	/// @param path 图片路径（相对当前工作目录）
	Texture(const std::string& path);
	/// @brief 释放本地数据并删除纹理对象
	~Texture();

	/// @brief 将纹理绑定到指定纹理槽
	/// @param slot 纹理单元编号（对应 GL_TEXTURE0 + slot）
	void Bind(unsigned int slot = 0) const;
	/// @brief 解绑纹理
	void Unbind() const;

	/// @brief 获取纹理宽度（像素）
	inline int GetWidth() const { return m_Width; }
	/// @brief 获取纹理高度（像素）
	inline int GetHeight() const { return m_Height; }
};

