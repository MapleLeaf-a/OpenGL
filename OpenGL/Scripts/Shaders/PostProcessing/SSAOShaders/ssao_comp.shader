#version 430 core //GL 4.3以上才支持ComputeShader

//每个工作组16*16*1个线程
layout(local_size_x = 16, local_size_y = 16, local_size_z = 1) in;

//图像读写:输出图像，绑定到image的0号槽位，格式(rgba8)必须和纹理内部格式一致
layout(rgba8, binding = 0) writeonly uniform image2D u_AOImage;

//采样器纹理:sceneFBO的深度纹理
uniform sampler2D u_Depth;

//投影矩阵的逆
uniform mat4 u_InvProj;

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
    vec3 P  = Reconstruct(pixel.x, pixel.y, size);
    vec3 PL = Reconstruct(pixel.x - 1, pixel.y, size);
    vec3 PR = Reconstruct(pixel.x + 1, pixel.y, size);
    vec3 PU = Reconstruct(pixel.x, pixel.y + 1, size);
    vec3 PD = Reconstruct(pixel.x, pixel.y - 1, size);

    vec3 dx = (abs(PL.z - P.z) < abs(PR.z - P.z)) ? (P - PL) : (PR - P);
    vec3 dy = (abs(PD.z - P.z) < abs(PU.z - P.z)) ? (P - PD) : (PU - P);

    vec3 N = cross(dx, dy);
    N = normalize(N);
    // imageStore(u_AOImage, pixel, vec4(N * 0.5 + 0.5, 1.0));


    uint seed = uint(pixel.x) >> 16 | uint(pixel.y);
    

    // //采样深度纹理得到当前像素深度
    // float depth = texelFetch(u_Depth, pixel, 0).r;

    // float occlusion = 0.0;
    // float bias = 0.000005;
    // int n = 2;
    // int SAMPLE_COUNT = (2 * n + 1) * (2 * n + 1);
    // for (int x = -n; x <= n; x++)
    // {
    //     for (int y = -n; y <= n; y++)
    //     {
    //         if (x == 0 && y == 0) continue;
    //         float sceneZ = texelFetch(u_Depth, ivec2(pixel.x + x, pixel.y + y), 0).r;
    //         occlusion += sceneZ < depth - bias ? 1.0 : 0.0;
    //     }
    // }

    // float ao = 1.0 - occlusion / SAMPLE_COUNT; //非遮挡点的比例

    // //写入输出图像
    // imageStore(u_AOImage, pixel, vec4(ao, ao, ao, 1.0));
}