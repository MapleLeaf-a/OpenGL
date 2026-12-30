## 什么是SSR
![](./SSR.jpg)

## 关于penetration
深度缓冲只存最靠前的表面（相当于无限薄的纸片），所以假定表面向后再延伸 u_Thickness 厚；0 < penetration < u_Thickness 才算命中。否则会把「从物体背后的空气中飞过」误判成命中
```cpp
float penetration = sceneZ - pos.z;
if (penetration > 0.0 && penetration < u_Thickness) //已经穿过了表面
{
    hit = true;
    hitUV = (vec2(marchPointPixel) + 0.5) / vec2(size);
    break;
}
```

## 关于菲涅尔项
```cpp
//加入菲涅尔项(Schlick's近似)启发地对不同视角进行不同的反射加权
//取非金属常用的4%(0.04)反射
float costheta = max(dot(N, -V), 0.0);
float fresnel = 0.04 + 0.96 * pow(1 - costheta, 5);
```

### 添加菲涅尔项对画面质量的提升是巨大的！
- 对比
- 未加菲涅尔项
![](./未加菲涅尔项.png) 
- 添加菲涅尔项后
![](./加菲涅尔项.png)

## 一个有趣的发现（
星铁也是SSR的
![](./星铁1.png)
![](./星铁2.png)