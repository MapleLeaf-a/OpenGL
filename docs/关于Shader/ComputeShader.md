## 什么是计算着色器(ComputeShader)
是 GPU 上一种专门用于通用并行计算的着色器程序，它不负责画三角形或像素，而是把 GPU 当成一个大规模并行处理器来用。
**独立于渲染管线之外**，可以读取任意内存（纹理、缓冲区），也可以写入任意位置（而不仅仅是当前像素）

glDispatchCompute 是 OpenGL 中启动 Compute Shader（计算着色器）执行的唯一入口
```cpp
void glDispatchComput(GLuint num_groups_x, GLuint num_groups_y, GLuint num_groups_z);
```
# TOCOMPLETE
## 工作组(Work Group)
## 为什么采用ComputeShader做SSAO？