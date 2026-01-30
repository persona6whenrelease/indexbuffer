#include <vector>
#include <Windows.h>
#include <DirectXMath.h>



struct FVertexSimple
{
	float x, y, z;  // position
	float w;
	float r, g, b, a; // color
};

struct FVector
{
	float x, y, z;

};

struct FConstants
{
	DirectX::XMMATRIX world; // 64btye 이미 16 배수
};

struct AABB
{

	FVector min; // 상자의 왼쪽 - 아래 - 뒤 좌표
	FVector max; // 상자의 오른쪽 - 위 - 앞 좌표
};


class GameObject
{

private:
	// vector 자체는 정적 영역에 할당
	// 실제 데이터는 heap영역에 할당된다.
	static std::vector<FVertexSimple> CubeVertexBuffer;
	static std::vector<UINT> CubeIndexBuffer;

	FVector position;
	FVector rotation;
	FVector scale;
	FVector velocity;

public:
	// lazy initialization

	GameObject(float x, float y)
	{

		// 0. 구조체, 변수 무조건 초기화
		


		// 1. 위치 초기화 (특히 Z를 0.5로 설정하여 화면에 보이게 함)
		position = { 0.0f, 0.0f, 0.5f };

		// 2. 속도 초기화 (Z 속도 0으로 고정)
		velocity = { x, y, 0.0f };


		rotation = { 0.0f, 0.0f, 0.0f };
		scale = { 0.3f ,0.3f ,0.3f };


		velocity.x = x;
		velocity.y = y;
	}


	static void InitBuffer(float scaleMod)
	{

		if (!CubeVertexBuffer.empty() or !CubeIndexBuffer.empty())
		{
			return;
		}

		CubeVertexBuffer = {
					{ -0.5f, -0.5f, -0.5f,  1.0f,  1.0f, 1.0f, 1.0f, 1.0f }, // 0: 좌하단 뒤 (Back-Bottom-Left)
					{ -0.5f,  0.5f, -0.5f,  1.0f,  1.0f, 1.0f, 0.0f, 1.0f }, // 1: 좌상단 뒤 (Back-Top-Left)
					{  0.5f,  0.5f, -0.5f,  1.0f,  1.0f, 0.0f, 0.0f, 1.0f }, // 2: 우상단 뒤 (Back-Top-Right)
					{  0.5f, -0.5f, -0.5f,  1.0f,  1.0f, 1.0f, 1.0f, 1.0f }, // 3: 우하단 뒤 (Back-Bottom-Right)
					{ -0.5f, -0.5f,  0.5f,  1.0f,  1.0f, 1.0f, 1.0f, 1.0f }, // 4: 좌하단 앞 (Front-Bottom-Left)
					{ -0.5f,  0.5f,  0.5f,  1.0f,  1.0f, 1.0f, 1.0f, 1.0f }, // 5: 좌상단 앞 (Front-Top-Left)
					{  0.5f,  0.5f,  0.5f,  1.0f,  1.0f, 0.0f, 0.5f, 1.0f }, // 6: 우상단 앞 (Front-Top-Right)
					{  0.5f, -0.5f,  0.5f,  1.0f,  0.5f, 0.5f, 0.0f, 1.0f }, // 7: 우하단 앞 (Front-Bottom-Right)
		};
		CubeIndexBuffer = {
			// Front face (Z+)
			4, 5, 6, 4, 6, 7,

			// Back face (Z-)
			0, 2, 1, 0, 3, 2,

			// Left face (X-)
			0, 1, 5, 0, 5, 4,

			// Right face (X+)
			3, 6, 2, 3, 7, 6,

			// Top face (Y+)
			1, 2, 6, 1, 6, 5,

			// Bottom face (Y-)
			0, 4, 7, 0, 7, 3
		};
	

	}

	static UINT getCubeVertexSize()
	{

		return static_cast<UINT>( CubeVertexBuffer.size());
	}

	static FVertexSimple* getVertexAddress()
	{

		return CubeVertexBuffer.data();
	}

	void setPosition(float scaleMod)
	{
		float axis = scaleMod / 2.0f;

		position.x += velocity.x;
		position.y += velocity.y;
		position.z += velocity.z;

		if (position.x < -1.0f + axis)
		{
			velocity.x *= -1;
		}
		if (position.x > 1.0f - axis)
		{
			velocity.x *= -1;
		}
		if (position.y > 1.0f - axis)
		{
			velocity.y *= -1;
		}
		if (position.y < -1.0f + axis)
		{
			velocity.y *= -1;
		}
	}

	void setRotation(FVector& refVec)
	{
		rotation = refVec;
	}

	void setScale(FVector& refVec)
	{
		scale = refVec;
	}

	static UINT getCubeIndexSize()
	{
		return static_cast<UINT>(CubeIndexBuffer.size());
	}

	static UINT* getIndexAddress()
	{
		return CubeIndexBuffer.data();
	}

	DirectX::XMMATRIX GetWorldMatrix()
	{
		// SRT 순서는 scale -> rotation -> translateion 순서

		DirectX::XMMATRIX mScale = DirectX::XMMatrixScaling(scale.x, scale.y, scale.z);
		DirectX::XMMATRIX mRotation = DirectX::XMMatrixRotationRollPitchYaw(rotation.x, rotation.y, rotation.z);
		DirectX::XMMATRIX mTranslation = DirectX::XMMatrixTranslation(position.x, position.y, position.z);


		DirectX::XMMATRIX world = mScale * mRotation * mTranslation;

		// shader 연산이 column matrix라서 transpose 하고 가야함
		
		return DirectX::XMMatrixTranspose(world);
	}

	AABB GetAABB()
	{
		AABB box;
		// 큐브의 절반 크기 ( 기본 크기 1.0 * 0.5 * 스케일)

		float halfx = 0.5f * scale.x;
		float halfy = 0.5f * scale.y;
		float halfz = 0.5f * scale.z;

		// 충돌구간 계산
		box.min = { position.x - halfx, position.y - halfy , position.z - halfz };
		box.max = { position.x + halfx, position.y + halfy , position.z + halfz };

		return box;
	};

	void velocityReverse()
	{
		velocity.x *= -1;
		velocity.y *= -1;

	}
	
};