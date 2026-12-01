## 阴影映射（Shadow Mapping）：
一种两遍渲染技术，先从光源视角渲染得到深度图，再从摄像机视角渲染场景，通过比较深度来判断点是否在阴影中
![](./1.jpg)

#### 问题一：阴影图怎么渲？
在主渲染Pass前加一个Pass，用于渲染深度图，而深度图我们将其作为一个FBO对象，正如ShadowMap.h中持有FBO一样
```cpp
//渲染深度Pass
renderer.RenderShadowPass(scene, light, shadowMap, shadowShader);
```
```cpp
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
```
当设置完各矩阵之后，CPU端完成准备工作，将接下来的步骤交给GPU端OpenGL预设的图形管线[^1]

而Shadow的vert Shader很简单，只需要接收传入的各Mesh的Model矩阵、光源的VP矩阵即可算出在光源空间下各物体的位置信息
```glsl
//从光源视角渲染一遍场景
gl_Position = u_LightProj * u_LightView * u_Model * vec4(position, 1.0);
```

Shadow的Frag shader就啥也不用做了，深度之后会在图形管线的深度写入阶段写入

GPU端结束后，回到CPU，在主渲染Pass中我们就可以用Shadow的深度纹理了

[^1]:![](./图形管线.png)
从顶点Shader->图元装配->光栅化->片元Shader->逐片元操作(Alpha测试、模板测试、深度测试、深度写入、混合)最终写入到GPU中预先分配的纹理中（由FBO在CPU端分配的(FrameBuffer.h line: 143-159)）