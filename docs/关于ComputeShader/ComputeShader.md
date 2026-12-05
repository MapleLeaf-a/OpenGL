## 什么是计算着色器(ComputeShader)
是 GPU 上一种专门用于通用并行计算的着色器程序，它不负责画三角形或像素，而是把 GPU 当成一个大规模并行处理器来用。
**独立于渲染管线之外**，可以读取任意内存（纹理、缓冲区），也可以写入任意位置（而不仅仅是当前像素）

glDispatchCompute 是 OpenGL 中启动 Compute Shader（计算着色器）执行的唯一入口
```cpp
void glDispatchComput(GLuint num_groups_x, GLuint num_groups_y, GLuint num_groups_z);
```
## ComputeShader是怎么工作的
![](./1.png)

## Renderer中做SSAO的相关函数
### Shader相关 
- gl_GlobalInvocationID
是 Compute Shader 中最核心、最常用的内置变量，它唯一标识了当前线程的全局唯一ID，在SSAO中即是屏幕像素的全局绝对坐标，类型：uvec3（无符号整数 3D 向量）
gl_GlobalInvocationID 的计算公式是：
$GlobalInvocationID = WorkGroupID * WorkGroupSize(工作组数) + LocalInvocationID$
gl_WorkGroupID:当前是第几个工作组（比如第 1 组）
gl_LocalInvocationID:当前工人在组内的编号

- texelFetch
是 GLSL 中专门用于“精确读取单个像素（纹素）”的内置函数
![](./2.png)
    ```glsl
    //函数签名
    gvec4 texelFetch(gsampler2D sampler, ivec2 P, int lod);
    ```
|参数|	含义|
|:---:|:---:|
|sampler|	你的纹理，比如 u_DepthTexture。|
|P|	整数坐标 ivec2(x, y)，这里填的是真实的像素位置（比如 1920x1080 里的 (150, 200)），不需要除以宽高归一化。|
|lod|	Mipmap 层级。通常填 0（读取最高清的原图）。|

### OpenGL函数
- glBindImageTexture：是 OpenGL 中将纹理绑定到计算着色器（Compute Shader）的 Image 单元的专用函数
如果说 glBindTexture 是让着色器“只读”地采样纹理（比如你的 Blinn-Phong 贴图），那么 glBindImageTexture 就是让着色器“直接读写”纹理的任意像素（比如在 SSAO 里写入模糊后的结果）
  ```cpp
  //函数签名
  void glBindImageTexture(
    GLuint unit,          // Image 单元索引（对应 Shader 里的 binding = X）
    GLuint texture,       // 要绑定的纹理 ID
    GLint level,          // Mipmap 级别（通常填 0）
    GLboolean layered,    // 是否是纹理数组/立方体贴图（通常 GL_FALSE）
    GLint layer,          // 层索引（通常填 0）
    GLenum access,        // 访问权限（只读、只写、读写）
    GLenum format         // 纹理的内部格式（必须与创建时一致）
    );
  ```

- glMemoryBarrier
  ```cpp
  glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT |
                  GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
  ```
![](./3.png)

## 为什么采用ComputeShader做SSAO？