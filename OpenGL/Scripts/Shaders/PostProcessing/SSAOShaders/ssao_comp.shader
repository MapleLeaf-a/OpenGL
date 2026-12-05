#version 430 core //GL 4.3以上才支持ComputeShader

//每个工作组16*16*1个线程
layout(local_size_x = 16, local_size_y = 16, local_size_z = 1) in;

//图像读写:输出图像，绑定到image的0号槽位，格式(rgba8)必须和纹理内部格式一致
layout(rgba8, binding = 0) writeonly uniform image2D u_AOImage;

//采样器纹理:sceneFBO的深度纹理
uniform sampler2D u_Depth;

void main()
{
    //当前像素坐标
    ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    //目标纹理尺寸
    ivec2 size = imageSize(u_AOImage);

    //边界检查：dispatch的线程数一般多于像素数量，多的必须挡掉
    if (pixel.x >= size.x || pixel.y >= size.y) return;
    
    //采样深度纹理得到当前像素深度
    float depth = texelFetch(u_Depth, pixel, 0).r;

    float occlusion = 0.0;
    float bias = 0.000005;
    int n = 2;
    int SAMPLE_COUNT = (2 * n + 1) * (2 * n + 1);
    for (int x = -n; x <= n; x++)
    {
        for (int y = -n; y <= n; y++)
        {
            if (x == 0 && y == 0) continue;
            float sceneZ = texelFetch(u_Depth, ivec2(pixel.x + x, pixel.y + y), 0).r;
            occlusion += sceneZ < depth - bias ? 1.0 : 0.0;
        }
    }

    float ao = 1.0 - occlusion / SAMPLE_COUNT; //非遮挡点的比例

    //写入输出图像
    imageStore(u_AOImage, pixel, vec4(ao, ao, ao, 1.0));
}