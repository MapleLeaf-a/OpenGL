#version 430 core

//每个工作组16*16*1个线程
layout(local_size_x = 16, local_size_y = 16, local_size_z = 1) in;

//图像读写:输出图像，绑定到image的0号槽位，格式(rgba16)必须和纹理内部格式一致
layout(rgba16f, binding = 0) writeonly uniform image2D u_SSRImage;

//采样器纹理:sceneFBO的深度纹理
uniform sampler2D u_Depth;
//颜色纹理
uniform sampler2D u_Color;

//投影矩阵的逆
uniform mat4 u_InvProj;

//投影矩阵，用于把采样点投回屏幕
uniform mat4 u_Proj;

//每次光线步进的距离
uniform float u_Step;

//光线步进的次数
uniform int u_StepCount;

//表面向后延伸的厚度
uniform float u_Thickness;

//间接光强度
uniform float u_Strength;

uniform int u_DebugMode;

//将屏幕空间的像素逆变换回视空间
vec3 Reconstruct(int px, int py, ivec2 size)
{
    ivec2 p = ivec2(px, py);
    vec2 uv = (vec2(p) + 0.5) / vec2(size);
    float d = texelFetch(u_Depth, p, 0).r;
    vec3 ndc = vec3(uv * 2.0 - 1.0, d * 2.0 - 1.0);
    vec4 vPrime = u_InvProj * vec4(ndc, 1.0);
    vec3 v = vPrime.xyz / vPrime.w;
    return v;
}

void main()
{
    //当前像素坐标
    ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    //目标纹理尺寸
    ivec2 size = imageSize(u_SSRImage);

    //边界检查：dispatch的线程数一般多于像素数量，多的必须挡掉
    if (pixel.x >= size.x || pixel.y >= size.y) return;

    //重建法线
    vec3 P  = Reconstruct(pixel.x, pixel.y, size); //视空间下像素的位置
    vec3 PL = Reconstruct(pixel.x - 1, pixel.y, size);
    vec3 PR = Reconstruct(pixel.x + 1, pixel.y, size);
    vec3 PU = Reconstruct(pixel.x, pixel.y + 1, size);
    vec3 PD = Reconstruct(pixel.x, pixel.y - 1, size);

    vec3 dx = (abs(PL.z - P.z) < abs(PR.z - P.z)) ? (P - PL) : (PR - P);
    vec3 dy = (abs(PD.z - P.z) < abs(PU.z - P.z)) ? (P - PD) : (PU - P);

    vec3 N = cross(dx, dy);
    N = normalize(N);

    vec3 V = normalize(P); //视空间下相机的位置就是原点,而reflect函数要求入射方向指向表面(相机->表面)
    vec3 R = reflect(V, N);

    //光线步进的起点
    vec3 pos = P + N * 0.02;
    //是否打到
    bool hit = false;
    //打中的位置的UV
    vec2 hitUV = vec2(0.0);

    for (int i = 0; i < u_StepCount; i++)
    {
        //步进
        pos += R * u_Step;

        //把pos投回屏幕
        vec4 clip = u_Proj * vec4(pos, 1.0); //Proj投影
        if (clip.w <= 0.0) break; //采样点在相机后面，舍去
        vec2 ndc = clip.xy / clip.w; //转到ndc
        if (abs(ndc.x) > 1.0 || abs(ndc.y) > 1.0) break; //采样点出屏了，舍去
        //映射得到屏幕空间对应的像素
        ivec2 marchPointPixel = clamp(ivec2( (ndc * 0.5 + 0.5) * vec2(size) ),
                                       ivec2(0), size - 1);
        //距离相机最近的Z值
        float sceneZ = Reconstruct(marchPointPixel.x, marchPointPixel.y, size).z;
        
        float penetration = sceneZ - pos.z;
        if (penetration > 0.0)// && penetration < u_Thickness) //已经穿过了表面
        {
            hit = true;
            hitUV = (vec2(marchPointPixel) + 0.5) / vec2(size);
            break;
        }
    }

    vec4 indirectColor = vec4(0.0, 0.0, 0.0, 0.0);
    if (hit)
    {
        indirectColor = vec4(texture(u_Color, hitUV).rgb, 1.0);
    }

    if (u_DebugMode == 6) imageStore(u_SSRImage, pixel, indirectColor);
    
    vec2 pixelUV = (vec2(pixel) + 0.5) / vec2(size);
    vec4 color = vec4(texture(u_Color, pixelUV).rgb, 1.0);

    //加入菲涅尔项(Schlick's近似)启发地对不同视角进行不同的反射加权
    //取非金属常用的4%(0.04)反射
    float costheta = max(dot(N, -V), 0.0);
    float fresnel = 0.04 + 0.96 * pow(1 - costheta, 5);

    if (u_DebugMode == 7) imageStore(u_SSRImage, pixel, color + indirectColor * fresnel * u_Strength);

}