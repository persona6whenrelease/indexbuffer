#include "Renderer.cpp"
#include <random>
#include <cmath>


#include "ImGui/imgui.h"
#include "ImGui/imgui_internal.h"
#include "ImGui/imgui_impl_dx11.h"
#include "ImGui/imgui_impl_win32.h"


// static 전역 공간에서 선언해줄 것
std::vector<FVertexSimple> GameObject::CubeVertexBuffer;
std::vector<UINT> GameObject::CubeIndexBuffer;

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT  msg, WPARAM wParam, LPARAM lParam);

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{

	switch (message)
	{
	case WM_DESTROY:
		//signal that the app should quit
		PostQuitMessage(0);
		break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}

	return 0;
}

inline std::vector<FVertexSimple> CreateCube_8vertex()
{
	return {
		{ -0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f, 1.0f }, // 0: 좌하단 뒤 (Back-Bottom-Left)
		{ -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 0.0f, 1.0f }, // 1: 좌상단 뒤 (Back-Top-Left)
		{  0.5f,  0.5f, -0.5f,  1.0f, 0.0f, 0.0f, 1.0f }, // 2: 우상단 뒤 (Back-Top-Right)
		{  0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f, 1.0f }, // 3: 우하단 뒤 (Back-Bottom-Right)
		{ -0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f, 1.0f }, // 4: 좌하단 앞 (Front-Bottom-Left)
		{ -0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f, 1.0f }, // 5: 좌상단 앞 (Front-Top-Left)
		{  0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 0.5f, 1.0f }, // 6: 우상단 앞 (Front-Top-Right)
		{  0.5f, -0.5f,  0.5f,  0.5f, 0.5f, 0.0f, 1.0f }, // 7: 우하단 앞 (Front-Bottom-Right)
	};

}

inline std::vector<UINT> CreateCube_indexbuffer()
{

	return {
		// Front face (Z+)
		4, 5, 6,
		4, 6, 7,

		// Back face (Z-)
		0, 2, 1,
		0, 3, 2,

		// Left face (X-)
		0, 1, 5,
		0, 5, 4,

		// Right face (X+)
		3, 6, 2,
		3, 7, 6,

		// Top face (Y+)
		1, 2, 6,
		1, 6, 5,

		// Bottom face (Y-)
		0, 4, 7,
		0, 7, 3
	};

}



inline bool CheckCollision(const AABB& a, const AABB& b)
{
	// 1. X축 검사 (겹치지 않으면 즉시 false)
	if (a.max.x < b.min.x || a.min.x > b.max.x) return false;

	// 2. Y축 검사
	if (a.max.y < b.min.y || a.min.y > b.max.y) return false;

	// 3. Z축 검사
	if (a.max.z < b.min.z || a.min.z > b.max.z) return false;

	// 3축 모두 겹침 -> 충돌!
	return true;
};

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)
{
	// window class name
	WCHAR WindowClass[] = L"JungleWindowClass";

	// window titlebar name
	WCHAR Title[] = L"Game Tech Lab";


	// 메시지 처리함수 WndProc의 함수 포인터를 WindowClass 구조체에 할당한다.
	WNDCLASSW wndclass = { 0, WndProc, 0,0,0,0,0,0,0, WindowClass };

	// register window class
	RegisterClassW(&wndclass);

	// 1024 x 1024 size window create
	HWND hWnd = CreateWindowExW(0, WindowClass, Title, WS_POPUP | WS_VISIBLE | WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1024, 1024, nullptr, nullptr, hInstance, nullptr);


	bool bIsExit = false;

	// renderer class 생성
	URenderer renderer;

	// D3D11 생성 함수 호출
	renderer.create(hWnd);

	// shader create
	renderer.CreateShader();

	renderer.CreateRasterizerState();
	//상수버퍼를 위한 크기 할당
	renderer.CreateConstantBuffer();


	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	ImGui_ImplWin32_Init((void*)hWnd);
	ImGui_ImplDX11_Init(renderer.getDevice(), renderer.getDeviceContext());


	float scaleMod = 0.3;
	UINT arr_len = 3;
	
	//GameObject 생성
	GameObject** objectArr = new GameObject * [arr_len];

	std::random_device rd;
	std::mt19937 gen(rd());
	std::uniform_real_distribution<float> dis(-1.0f, 1.0f);

	float x_unit = 0.01f;
	float y_unit = 0.01f;

	// 각기 다른 속도를 가지고 object 생성
	for (UINT i = 0; i < arr_len; i++)
	{
		float random_value = dis(gen) + 1.0f;
		float random_value1 = dis(gen) - 1.0f;
		float x_val = x_unit * (i + 1) * random_value;
		float y_val = y_unit * (i + 1) * random_value1;

		objectArr[i] = new GameObject(x_val, y_val);
	}
	GameObject::InitBuffer(scaleMod);


	FVector rotate = { 0.0f , 0.0f ,  static_cast<float>(0.01f * std::_Pi_val) };
	float angle_velocity = static_cast<float>(0.05 * std::_Pi_val);


	UINT numVertices = GameObject::getCubeVertexSize();
	UINT byteWidth = static_cast<UINT>(sizeof(FVertexSimple) * numVertices);

	// 크기가 고정된 vertexbuffer이기 때문에 미리 생성
	renderer.CreateVertexBuffer( GameObject::getVertexAddress(), byteWidth);


	UINT numIndices = GameObject::getCubeIndexSize();
	renderer.CreateIndexBuffer(GameObject::getIndexAddress(), numIndices);

	while (bIsExit == false) {



		MSG msg;

		//operate no more message
		while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {

			//translate key message
			TranslateMessage(&msg);

			//send message property window procesure , message moved to WndProc
			DispatchMessage(&msg);

			if (msg.message == WM_QUIT) {
				bIsExit = true;
				break;
			}

		}

		///////////////////////////////////////
		/////// write code down here  /////////
		///////////////////////////////////////


		// prepare
		renderer.Prepare();
		renderer.PrepareShader();



		for (UINT i = 0; i < arr_len; i++)
		{
			objectArr[i]->setPosition(scaleMod);

			rotate.z += std::fmod(angle_velocity , 360.f);

			objectArr[i]->setRotation(rotate);
			DirectX::XMMATRIX temp = objectArr[i]->GetWorldMatrix();
			renderer.UpdateConstant(temp);
			
			// 충돌검사 로직
			for (UINT j = 0; j < arr_len; j++)
			{
				for (UINT k = j + 1; k < arr_len; k++)
				{

					AABB boxA = objectArr[j]->GetAABB();
					AABB boxB = objectArr[k]->GetAABB();

					// 충돌 발생
					if (CheckCollision(boxA, boxB)) {

						objectArr[j]->velocityReverse();
						objectArr[k]->velocityReverse();

					}
				}

			}
			renderer.RenderPrimitive(numIndices);
		}


		// ready for ImGUi rendering , controll setting, rendering request
		ImGui_ImplDX11_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();

		// 이후 ImGui UI 컨트롤 추가는 ImGui::NewFrame()과 ImGui::Render() 사이인 여기에 위치합니다.
		ImGui::Begin("Jungle Property Window");
		ImGui::Text("test");




		ImGui::End();
		ImGui::Render();
		ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());



		//change back buffer with front buffer
		renderer.SwapBuffer();


	}
	//delete ImGui
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	for (UINT i = 0; i < arr_len; i++)
	{
		delete objectArr[i];
	}

	delete[] objectArr;
	renderer.ReleaseShader();
	renderer.ReleaseRasterizerState();
	renderer.Release();
}