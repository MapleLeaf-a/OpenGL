#version 430 core //GL 4.3以上才支持ComputeShader

//每个工作组16*16*1个线程
layout(local_size_x = 16, local_size_y = 16, local_size_z = 1) in;

//图像读写:输出图像，绑定到image的0号槽位，格式(rgba16)必须和纹理内部格式一致
layout(rgba16f, binding = 0) writeonly uniform image2D u_AOImage;

//采样器纹理:sceneFBO的深度纹理
uniform sampler2D u_Depth;

//sceneFBO的颜色纹理
uniform sampler2D u_Color;

//投影矩阵的逆
uniform mat4 u_InvProj;

//投影矩阵，用于把采样点投回屏幕
uniform mat4 u_Proj;

//视空间采样半径
uniform float u_Radius; 

//深度偏移，抑制自遮挡，真实表面比采样点"明显更近"才算遮挡
uniform float u_Bias;

//调试模式，"Normal"法线贴图, "SSAO"SSAO贴图, "Scene with SSAO off", "Scene with SSAO on"
uniform int u_DebugMode;

//采样数量
uniform int u_SampleCount;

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

//PCG风格整数哈希，会改变传入数，给一个稳定的伪随机流，返回uint范围
uint PcgHash(inout uint state)
{
    state = state * 747796405u + 2891336453u; //大素数乘法打散原始数，加上大数
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}
//映射到[0.0, 1.0)
float Rand(inout uint seed) 
{
    return float(PcgHash(seed)) * (1.0 / 4294967296.0);
}

//均匀半球采样，传入随机数种子
vec3 UniformHemiRandomSample(inout uint seed)
{
    float u1 = Rand(seed);
    float u2 = Rand(seed);
    float phi = 2.0 * 3.14159265 * u1;
    float z = u2;
    float rho = sqrt(1.0 - z * z);
    return vec3(rho * cos(phi), rho * sin(phi), z);
}

void main()
{
    //当前像素坐标
    ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    //目标纹理尺寸
    ivec2 size = imageSize(u_AOImage);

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
    if (u_DebugMode == 0){ //只输出法线贴图
        imageStore(u_AOImage, pixel, vec4(N * 0.5 + 0.5, 1.0));
        return;
    }

    //直接用dx当切线
    vec3 T = normalize(dx);
    //副切线用N,T叉乘
    vec3 B = cross(N, T);
    //构建TBN矩阵
    mat3 TBN = mat3(T, B, N);

    
    //开始采样！

    uint seed = uint(pixel.x) << 16 | uint(pixel.y);

    float occlusion = 0.0;
    vec3 indirect = vec3(0.0);
    for (int i = 0; i < u_SampleCount; i++)
    {
        //半球随机均匀采样
        vec3 localDir = UniformHemiRandomSample(seed);
        vec3 samplePoint = P + TBN * localDir * u_Radius; //视空间下的采样点

        //投影回屏幕
        vec4 clip = u_Proj * vec4(samplePoint, 1.0); //Proj投影
        if (clip.w <= 0.0) continue; //采样点在相机后面，舍去
        vec2 ndc = clip.xy / clip.w; //转到ndc
        if (abs(ndc.x) > 1.0 || abs(ndc.y) > 1.0) continue; //采样点出屏了，舍去

        //映射得到屏幕空间对应的像素
        ivec2 samplePointPixel = clamp(ivec2( (ndc * 0.5 + 0.5) * vec2(size) ),
                                       ivec2(0), size - 1);

        float sceneZ = Reconstruct(samplePointPixel.x, samplePointPixel.y,
                        size).z; //采样点在depth buffer里面对应位置(samplePointPixel)的深度值，不一定是这个采样点的深度
        //之所以要重建是因为depth buffer值是[0.0,1.0]的,不能直接和采样点真实深度去比
        float sampleZ = samplePoint.z; //采样点深度
        
        //距离衰减：采到的像素和当前片元深度差太大 → 判定为"另一个物体"，不参与遮蔽。abs(P.z - sceneZ) 越小说明是同一面墙，权重越高；超过 u_Radius 就衰减到 0
        float rangeCheck = smoothstep(0.0, 1.0, u_Radius / abs(P.z - sceneZ));

        if (sampleZ < sceneZ - u_Bias) //被挡住
        {
            occlusion += rangeCheck;

            //屏幕对应像素的UV
            vec2 samplePointUV = (vec2(samplePointPixel) + 0.5) / vec2(size);

            indirect += texture(u_Color, samplePointUV).rgb * rangeCheck; //遮挡面的颜色,作为间接光给当前像素
        }
        else //没被挡住，理论上应该采样环境贴图再加进去的
        {
            
        }
    }

    float ao = 1.0 - occlusion / u_SampleCount; //非遮挡点的比例
    
    vec3 indirectColor = indirect / u_SampleCount; //平均不同采样点(可能)传来的间接光

    //写入输出图像
    imageStore(u_AOImage, pixel, vec4(indirectColor, ao));
}