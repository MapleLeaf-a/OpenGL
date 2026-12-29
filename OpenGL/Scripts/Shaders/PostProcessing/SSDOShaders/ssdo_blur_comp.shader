#version 430 core

//每个工作组16*16*1个进程
layout (local_size_x = 16, local_size_y = 16, local_size_z = 1) in;

//经过Blur的SSDO图
layout (rgba16f, binding = 0) writeonly uniform image2D u_OutImage;

//传入的SSDO图
uniform sampler2D u_SSDO;

//sceneFBO的颜色纹理
uniform sampler2D u_Color;

//模糊半径
uniform int u_BlurRadius;


uniform int u_DebugMode;

void main()
{
    //当前像素坐标
    ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);

    //目标纹理尺寸
    ivec2 size = imageSize(u_OutImage);

    //边界检查
    if (pixel.x >= size.x || pixel.y >= size.y) return;

    //对每个像素做卷积
    vec4 data = vec4(0.0);

    for (int y = -u_BlurRadius; y <= u_BlurRadius; y++)
    {
        for (int x = -u_BlurRadius; x <= u_BlurRadius; x++)
        {
            ivec2 p = clamp(pixel + ivec2(x, y), ivec2(0), size - 1);

            data += texelFetch(u_SSDO, p, 0); //rgb:indirectColor,a:ao
        }
    }

    int count = (2 * u_BlurRadius + 1) * (2 * u_BlurRadius + 1);

    data /= count;

    if (u_DebugMode == 4)
    {
        imageStore(u_OutImage, pixel, data);
    }
    else if (u_DebugMode == 5)
    {
        vec2 uv = (vec2(pixel) + 0.5) / vec2(size);
        vec3 sceneColor = texture(u_Color, uv).rgb;
        float ao = data.a;
        vec3 indirectColor = data.rgb;
        imageStore(u_OutImage, pixel, vec4(sceneColor * ao + indirectColor, 1.0));
    }
}