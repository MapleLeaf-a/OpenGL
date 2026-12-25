/// @file Transform.h
/// @brief 变换组件：位置 / 四元数旋转（ZXY 欧拉编辑层）/ 缩放，含父子层级。

#pragma once

#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/quaternion.hpp"

class GameObject;

/// @brief 变换：本地 TRS + 父子层级，世界矩阵按需缓存（脏标记向下传播）。
class Transform
{
public:
	/// @brief 构造：单位位置/旋转/缩放
	/// @param owner 所属 GameObject
	Transform(GameObject* owner) : m_LocalPosition(0.0f),
	 m_LocalRotation(glm::quat(1.0f, 0.0f, 0.0f, 0.0f)),
	 m_LocalScale(1.0f), m_Parent(nullptr), m_Dirty(true), m_Owner(owner) { UpdateModelMatrix(); }

	Transform(const glm::vec3& position, const glm::quat& quaternion, const glm::vec3& scale, GameObject* owner)
		: m_LocalPosition(position), m_LocalRotation(quaternion), m_LocalScale(scale), m_Parent(nullptr), m_Dirty(true), m_Owner(owner)
		{ UpdateModelMatrix(); }

	Transform(const glm::vec3& position, const glm::vec3& eulerDegrees, const glm::vec3& scale, GameObject* owner)
		: m_LocalPosition(position), m_LocalScale(scale), m_Parent(nullptr), m_Dirty(true), m_Owner(owner)
	{
		SetRotation(eulerDegrees); //用欧拉角设置旋转
		UpdateModelMatrix();
	}

	/// @brief 父子层级
	/// @param parent 新父节点（nullptr 表示自己成为根父物体）
	//父子层级
	void SetParent(Transform* parent)
	{
		if (m_Parent == parent) return;

        if (m_Parent != nullptr)
        { //如果已经有父物体，从旧父物体中移除自己
            m_Parent->DetachChild(this);
        }
        m_Parent = parent; //设置新父物体
        if (parent)
        {    
            parent->AttachChild(this); //把自己加入新父物体的子列表
        }

		SetDirty();
	}
	/// @brief 获取父节点（可能为 nullptr）
	Transform* GetParent() const { return m_Parent; }
	/// @brief 获取子节点列表
	const std::vector<Transform*>& GetChildren() const { return m_Children; }

	/// @brief 设置所属 GameObject
	void SetOwner(GameObject* owner) { m_Owner = owner; }
	/// @brief 获取所属 GameObject
	GameObject* GetOwner() const { return m_Owner; }

	/// @brief 设置本地位置
	void SetPosition(const glm::vec3& pos)
	{
		m_LocalPosition = pos;
		SetDirty();
	}
	/// @brief 获取本地位置
	const glm::vec3& GetPosition() const { return m_LocalPosition; }

	/// @brief 用欧拉角（度）设置旋转，旋转序与 Unity 一致为 ZXY
	/// @note X = ±90° 时存在万向锁（欧拉角表示的固有奇点）
	//用欧拉角设置旋转，旋转序同Unity一致(ZXY)，当X为90°时会不可避免地出现万向锁问题
	void SetRotation(const glm::vec3& eulerDegrees)
	{
		glm::quat qx = glm::angleAxis(glm::radians(eulerDegrees.x), glm::vec3(1, 0, 0)); //用x(归一化的)轴和一个弧度角构建一个四元数
		glm::quat qy = glm::angleAxis(glm::radians(-eulerDegrees.y), glm::vec3(0, 1, 0));
		glm::quat qz = glm::angleAxis(glm::radians(eulerDegrees.z), glm::vec3(0, 0, 1));
		m_LocalRotation = qy * qx * qz; //依次左乘应用变换,Z-X-Y
		SetDirty();

		m_EulerHint      = eulerDegrees;   
		m_EulerHintValid = true;           
		m_HasEulerHint   = true; 
	}
	/// @brief 直接设置旋转（四元数）
	void SetRotation(const glm::quat& quat)
	{
		m_LocalRotation = quat;
		SetDirty();

		m_EulerHintValid = false;
	}
	/// @brief 获取欧拉角（度，ZXY），带 Euler Hint 缓存以避免跳变
	glm::vec3 GetEulerAngles() const //因为是临时局部变量不能返回引用,只能拷贝
	{
		if (!m_EulerHintValid)
		{
			m_EulerHint = ComputeEulerNearestHint();
			m_EulerHintValid = true;
		}
		return m_EulerHint;
	}

	/// @brief 设置缩放
	//设置Scale
	void SetScale(const glm::vec3& scale) 
	{
		m_LocalScale = scale;
		SetDirty(); 
	}
	/// @brief 获取缩放
	const glm::vec3& GetScale() const { return m_LocalScale; }

	/// @brief 获取世界坐标（由世界矩阵取平移列）
	glm::vec3 GetWorldPosition() const
    {
        glm::mat4 world = GetModelMatrix();
        return glm::vec3(world[3][0], world[3][1], world[3][2]);
    }


	/// @brief 获取本地坐标系前方(看向-z方向)
	glm::vec3 GetForward() const
	{
		return m_LocalRotation * glm::vec3(0, 0, -1);
		/*这非常优雅！ m_rotation * 向量 就是把一个向量绕四元数旋转
		本地坐标系的三个轴（Forward/Right/Up）就是把世界坐标系的标准轴旋转到当前方向
		不用矩阵运算，直接四元数乘法，效率高且无精度损失*/
	}
	//获取本地坐标系的右方
	glm::vec3 GetRight() const
	{
		return m_LocalRotation * glm::vec3(1, 0 ,0);
	}
	//获取本地坐标系的上方
	glm::vec3 GetUp() const
	{
		return m_LocalRotation * glm::vec3(0, 1, 0);
	}

	/// @brief 获取世界坐标系下的前方（含父节点变换）
	//获取世界坐标系下的前方(考虑完整的父子层级,会累计父物体的变换)
	glm::vec3 GetWorldForward() const
    {
        glm::mat4 world = GetModelMatrix();
        return glm::normalize(glm::vec3(world * glm::vec4(0, 0, -1, 0)));
    }

	/// @brief 获取世界坐标系下的右方
	//获取世界坐标系下的右方
    glm::vec3 GetWorldRight() const
    {
        glm::mat4 world = GetModelMatrix();
        return glm::normalize(glm::vec3(world * glm::vec4(1, 0, 0, 0)));
    }

	/// @brief 获取世界坐标系下的上方
	//获取世界坐标系下的上方
    glm::vec3 GetWorldUp() const
    {
        glm::mat4 world = GetModelMatrix();
        return glm::normalize(glm::vec3(world * glm::vec4(0, 1, 0, 0)));
    }

	/// @brief 获取世界坐标系下的Model矩阵
	const glm::mat4& GetModelMatrix() const
	{
        if (m_Dirty)
		{
            UpdateModelMatrix();
        }
        return m_WorldMatrix;
    }
	/// @brief 用四元数左乘旋转（沿世界坐标系作用）
	void Rotate(const glm::quat& quat)
	{
		m_LocalRotation = quat * m_LocalRotation; //左乘,沿世界坐标系作用旋转
		SetDirty();

		m_EulerHintValid = false;
	}
	/// @brief 绕指定轴旋转（轴角，度）
	//用轴角旋转
	void Rotate(const glm::vec3& axis, float angleDegrees)
	{
		glm::vec3 a(axis.x, -axis.y, axis.z);
		glm::quat quat = glm::angleAxis(glm::radians(angleDegrees), glm::normalize(a));
		Rotate(quat);

		m_EulerHintValid = false;
	}

	/// @brief 获取矩阵是否需要更新的标志
	bool GetDirty() { return m_Dirty; }

	/// @brief 获取本地 TRS 矩阵（T * R * S）
	//获取局部矩阵
	glm::mat4 GetLocalMatrix() const
	{
		glm::mat4 translation = glm::translate(glm::mat4(1.0f), m_LocalPosition);
        glm::mat4 rotation = glm::mat4_cast(m_LocalRotation); //将四元数转换成4*4矩阵,有具体的数学公式,不需要再调用sin cos计算,效率更高
		glm::mat4 scale = glm::scale(glm::mat4(1.0f), m_LocalScale);
		return translation * rotation * scale;
	}

	/// @brief 平移本地位置
	void Translate(const glm::vec3& translation)
	{
		m_LocalPosition += translation;
		SetDirty();
	}
	/// @brief 让本 Transform 朝向目标位置
	/// @param worldTarget 目标（取其世界坐标）
	/// @param worldUp 世界上方向
	void LookAt(const Transform& worldTarget, const glm::vec3& worldUp = glm::vec3(0, 1, 0))
	{
        glm::vec3 lookDir = glm::normalize(worldTarget.GetWorldPosition() - this->GetWorldPosition());
        glm::vec3 right = glm::normalize(glm::cross(lookDir, worldUp)); //通过叉乘lookDir和世界坐标的Up(0,1,0)得到right
        glm::vec3 up = glm::normalize(glm::cross(right, lookDir));

       	glm::mat3 basis(right, up, -lookDir); //列主序的旋转矩阵:X=right,Y=up,Z=-lookDir(因为本地forward是-Z)
		SetRotation(glm::quat_cast(basis));
		SetDirty();
	}

private:
    mutable	glm::mat4 m_WorldMatrix; ///< 世界矩阵
	//本地坐标系(未考虑父物体)
	glm::quat m_LocalRotation;   ///< 四元数旋转
	glm::vec3 m_LocalPosition;   ///< 本地位置
	glm::vec3 m_LocalScale;      ///< 本地缩放

	Transform* m_Parent = nullptr;     ///< 父物体指针
	std::vector<Transform*> m_Children; ///< 子物体指针列表
	GameObject* m_Owner;               ///< 拥有这个Transform的GO
	
	mutable bool m_Dirty;              ///< 世界矩阵脏标记

	mutable glm::vec3 m_EulerHint{0.0f};   ///< 上一次的欧拉角缓存（Euler Hint）
	mutable bool m_EulerHintValid = false;  ///< 缓存是否有效
	mutable bool m_HasEulerHint = false;    ///< 是否已存在有效 hint（用于选最近解）

	/// @brief 根据本地 TRS + 父矩阵重建世界矩阵，并清除脏标记
	void UpdateModelMatrix() const
	{
		glm::mat4 local = GetLocalMatrix();

		if (m_Parent) //有父物体
		{
			m_WorldMatrix = m_Parent->GetModelMatrix() * local; //左乘应用父物体的ModelMatrix
		}
		else
		{
			m_WorldMatrix = local;
		}

        m_Dirty = false;
    }

	/// @brief 递归将本节点及其所有子节点标脏（遇到已脏则剪枝）
	//从父开始递归地设置所有子为脏
	void SetDirty()
	{
		//若父已脏，子必然脏，剪枝
		if (m_Dirty) return;
		m_Dirty = true;
		for (Transform* child : m_Children)
		{
			child->SetDirty();
		}
	}

	/// @brief 把 child 加入子列表（仅 SetParent 使用）
	void AttachChild(Transform* child)
    {
        if (!child || child == this) return;
        m_Children.push_back(child);
    }
	/// @brief 从子列表中移除 child（仅 SetParent 使用）
	void DetachChild(Transform* child) 
    {
        auto it = std::find(m_Children.begin(), m_Children.end(), child);
        if (it != m_Children.end())
        {
            m_Children.erase(it);
		}
    }

	/// @brief 将v±(n * 360°)归约到离ref最近的角度
	static inline float ToNearestDegree(float v, float ref)
	{
		return v + 360.0f * glm::round((ref - v) / 360.0f);
	}

	/// @brief 从四元数反解欧拉角，并选取离上次 hint 最近的一组等价解
	//计算最近的欧拉角Hint
	glm::vec3 ComputeEulerNearestHint() const
	{
		//从旋转矩阵R=R(-y)R(x)R(z)去反解欧拉角xyz
		const glm::mat3 R = glm::mat3_cast(m_LocalRotation);   //列主序:R[列][行]
		const float x = glm::degrees(std::asin(glm::clamp(-R[2][1], -1.0f, 1.0f)));
		const float z = glm::degrees(std::atan2(R[0][1], R[1][1])); //arctan(R10/R11)
		const float y = -glm::degrees(std::atan2(R[2][0], R[2][2])); //arctan(R02/R22)
		const glm::vec3 primary(x, y, z);

		if (!m_HasEulerHint) return primary; //从未编辑过,没参考点
	
		//有两组候选，分别是primary和翻转值，各自按分量360°吸附到旧hint
		const glm::vec3 flip(180.0f - primary.x, primary.y + 180.0f, primary.z + 180.0f);

		const glm::vec3 a = glm::vec3(ToNearestDegree(primary.x, m_EulerHint.x),
									  ToNearestDegree(primary.y, m_EulerHint.y),
									  ToNearestDegree(primary.z, m_EulerHint.z));

		const glm::vec3 b = glm::vec3(ToNearestDegree(flip.x, m_EulerHint.x),
									  ToNearestDegree(flip.y, m_EulerHint.y),
									  ToNearestDegree(flip.z, m_EulerHint.z));
		
		const glm::vec3 da = a - m_EulerHint;
		const glm::vec3 db = b - m_EulerHint;
		return (glm::dot(da, da) <= glm::dot(db, db)) ? a : b; //返回更接近旧hint的那组
	}
};

