#pragma once
#include "GameObject.cpp"
// D3D library link

#pragma comment(lib, "user32")
#pragma comment(lib , "d3d11")
#pragma comment(lib , "d3dcompiler")


// D3D headerfile



#include <d3d11.h>
#include <d3dcompiler.h>


class URenderer
{
private:

	// Directx11 Device (resource 요청) DeviceContext ( 필요한 기능 실행 & 관리 ) SwapChain(그림 그리기)를 위한 포인터

	ID3D11Device* Device = nullptr;
	ID3D11DeviceContext* DeviceContext = nullptr;
	IDXGISwapChain* SwapChain = nullptr;

	// 렌더링에 필요한 리소스 , 상태관리 변수
	ID3D11Texture2D* FrameBuffer = nullptr; // 화면 출력용 텍스쳐 ( 화면에 표시되는 정보)
	ID3D11RenderTargetView* FrameBufferRTV = nullptr; // 셰이더가 렌더링할 데이터를 식별 , 접근하기 위한 interface
	ID3D11RasterizerState* RasterizerState = nullptr; // 래스터라이저 상태


	FLOAT ClearColor[4] = { 0.025f, 0.025f, 0.025f, 1.0f }; // 화면을 초기화(clear)할 때 사용할 색상 (RGBA)
	D3D11_VIEWPORT viewportInfo; // 렌더링 영역을 정의한 Viewport 정보
	// 그림 그릴 영역



	ID3D11VertexShader* SimpleVertexShader;
	ID3D11PixelShader* SimplePixelShader;
	ID3D11InputLayout* SimpleInputLayout;


	unsigned int Stride; // data 읽을 때 사용할 단위 


	ID3D11Buffer* vertexBuffer = nullptr;
	ID3D11Buffer* constantBuffer = nullptr; // 셰이더에서 사용할 constantbuffer
	ID3D11Buffer* indexBuffer = nullptr;
	

	// D3D Device/context , swapchin 해제 함수
	void ReleaseDeviceAndSwapChain()
	{
		if (DeviceContext)
		{
			DeviceContext->Flush();
		}

		if (SwapChain)
		{
			SwapChain->Release();
			SwapChain = nullptr;
		}

		if (Device)
		{
			Device->Release();
			Device = nullptr;
		}

		if (DeviceContext)
		{
			DeviceContext->Release();
			DeviceContext = nullptr;
		}
	}
	// 프레임 버퍼 해제하기
	void ReleaseFrameBuffer()
	{
		if (FrameBuffer)
		{
			FrameBuffer->Release();
			FrameBuffer = nullptr;
		}

		if (FrameBufferRTV)
		{
			FrameBufferRTV->Release();
			FrameBufferRTV = nullptr;
		}
	}
public:


	void create(HWND hWnd)
	{

		CreateDeviceAndSwapChain(hWnd);
		CreateFrameBuffer();
		CreateRasterizerState();
	}

	// hWindow에서 사용할 D3D 장치 , 스왑 체인을 생성하는 함수

	void CreateDeviceAndSwapChain(HWND hWindow)
	{
		// D3D 기능 레벨을 정의하기 , enum 값 있음
		D3D_FEATURE_LEVEL featurelevels[] = { D3D_FEATURE_LEVEL_11_0 };

		// 스왑체인 설정 , 구조체 초기화
		DXGI_SWAP_CHAIN_DESC swapchaindesc = {};
		swapchaindesc.BufferDesc.Width = 0; // 창 크기에 맞게 자동설정
		swapchaindesc.BufferDesc.Height = 0;
		swapchaindesc.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM; // 색상 포맷
		swapchaindesc.SampleDesc.Count = 1; // 멀티 샘플링 비활성화 -> 픽셀에 들어갈 샘플 개수를 1개만 한다
		swapchaindesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; // 렌더 타겟으로 사용 
		swapchaindesc.BufferCount = 2; // 더블 버퍼링 하려고 세팅
		swapchaindesc.OutputWindow = hWindow; // 렌더링할 창 
		swapchaindesc.Windowed = true; // 창모드
		swapchaindesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD; // 스왑 방식 많이 권장됨

		//Direct3D 장치 , swapchain 생성
		D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
			D3D11_CREATE_DEVICE_BGRA_SUPPORT | D3D11_CREATE_DEVICE_DEBUG, featurelevels, ARRAYSIZE(featurelevels),
			D3D11_SDK_VERSION, &swapchaindesc, &SwapChain, &Device, nullptr, &DeviceContext);

		// 생성된 스왑 체인 정보 가져오기
		// 요청한 Desc랑 실제 Desc랑 같은지 확인할 때 사용가능
		SwapChain->GetDesc(&swapchaindesc);

		// 뷰포트 정보 설정 Topleft, TopRight , width , height , min_depth , max_depth
		viewportInfo = { 0.0f , 0.0f , static_cast<float>(swapchaindesc.BufferDesc.Width) , static_cast<float>(swapchaindesc.BufferDesc.Height),0.0f , 1.0f };

	}

	void CreateFrameBuffer()
	{
		// 스왑체인으로부터 백 버퍼 텍스처 가져오기


		//SwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&FrameBuffer);
		SwapChain->GetBuffer(0, IID_PPV_ARGS(&FrameBuffer)); // 동문, 강제 형변환이 싫다면 이런 방법도 존재


		// RTV 만들기
		D3D11_RENDER_TARGET_VIEW_DESC framebufferRTVdesc = {};
		framebufferRTVdesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM_SRGB; // 색상 포맷
		framebufferRTVdesc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D; // 2D texture

		// 실제 buffer resource , RTVdesc  바탕으로 만드는 bufferRTV 를 생성한다
		// FrameBuffer가 back buffer가 되면서 present 함수가 호출될 때 front buffer와 역할을 바꾼다.
		Device->CreateRenderTargetView(FrameBuffer, &framebufferRTVdesc, &FrameBufferRTV);

	}
	// 래스터라이저 상태 생성하는 함수
	void CreateRasterizerState()
	{
		// 3D -> 2D pixel을 그릴 때 사용할 규칙
		D3D11_RASTERIZER_DESC rasterizerdesc = {};
		rasterizerdesc.FillMode = D3D11_FILL_SOLID; // 채우기 모드
		rasterizerdesc.CullMode = D3D11_CULL_NONE; // 백 페이스 컬링 

		Device->CreateRasterizerState(&rasterizerdesc, &RasterizerState);
	}


	// 여태껏 설정한 back buffer와 front buffer를 교체해서 화면에 출력하겠다는 뜻
	void SwapBuffer()
	{
		SwapChain->Present(1, 0); // 1: VSync 활성화
	}

	// shader 만들고 세팅하기
	void CreateShader()
	{
		ID3DBlob* vertexshaderCSO;
		ID3DBlob* pixelshaderCSO;

		D3DCompileFromFile(L"ShaderW0.hlsl", nullptr, nullptr, "mainVS", "vs_5_0", 0, 0, &vertexshaderCSO, nullptr);

		Device->CreateVertexShader(vertexshaderCSO->GetBufferPointer(), vertexshaderCSO->GetBufferSize(), nullptr, &SimpleVertexShader);

		D3DCompileFromFile(L"ShaderW0.hlsl", nullptr, nullptr, "mainPS", "ps_5_0", 0, 0, &pixelshaderCSO, nullptr);

		Device->CreatePixelShader(pixelshaderCSO->GetBufferPointer(), pixelshaderCSO->GetBufferSize(), nullptr, &SimplePixelShader);

		// input layout desc
		D3D11_INPUT_ELEMENT_DESC layout[] =
		{
			{"POSITION" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
			{"COLOR" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 0 , 16 , D3D11_INPUT_PER_VERTEX_DATA, 0}
			// DXGI_FORMAT_R32G32B32_FLOAT float 3개 있다는 뜻
			//DXGI_FORMAT_R32G32B32A32_FLOAT float 4개 읽는다는 뜻 
		};

		/*
			InputSlot: 정점 데이터와 다른 버퍼를 쓸 것이므로, 보통 1번 슬롯(Slot 1)을 지정합니다. (0번은 정점 버퍼용)

			InputSlotClass: D3D11_INPUT_PER_INSTANCE_DATA로 설정해야 합니다. (이 데이터는 정점마다가 아니라, 인스턴스(물체) 하나를 다 그릴 때까지 유지된다는 뜻입니다.)

			InstanceDataStepRate: 1로 설정합니다. (인스턴스 1개를 그릴 때마다 데이터 포인터를 1칸 이동하라는 뜻입니다.)
		*/

		Device->CreateInputLayout(layout, ARRAYSIZE(layout), vertexshaderCSO->GetBufferPointer(), vertexshaderCSO->GetBufferSize(), &SimpleInputLayout);


		// 셰이더가 읽을  vertex 크기
		Stride = sizeof(FVertexSimple);


		vertexshaderCSO->Release();
		pixelshaderCSO->Release();


	}

	// rendering에 필요한 기본 세팅
	void Prepare()
	{
		//   RTV , 색상 세팅
		DeviceContext->ClearRenderTargetView(FrameBufferRTV, ClearColor);

		// 기본도형 삼각형으로 한다는 뜻 같음
		DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);


		// viewport setting
		DeviceContext->RSSetViewports(1, &viewportInfo);

		// 래스터라이저 세팅
		DeviceContext->RSSetState(RasterizerState);

		// output merge에서 렌더링에 사용할 RTV 주소 받아오기
		DeviceContext->OMSetRenderTargets(1, &FrameBufferRTV, nullptr);

		DeviceContext->OMSetBlendState(nullptr, nullptr, 0xffffffff);

	}

	// VSshader ,PSshader , InputLayout 세팅
	void PrepareShader()
	{
		DeviceContext->VSSetShader(SimpleVertexShader, nullptr, 0);
		DeviceContext->PSSetShader(SimplePixelShader, nullptr, 0);
		DeviceContext->IASetInputLayout(SimpleInputLayout);

		// ★중요: 파이프라인에 인덱스 버퍼 장착
		// DXGI_FORMAT_R32_UINT: std::vector<UINT>가 32비트이기 때문
		DeviceContext->IASetIndexBuffer(indexBuffer, DXGI_FORMAT_R32_UINT, 0);

		if (constantBuffer)
		{
			// shader 준비 과정에서 상수버퍼 사용을 vertex shader에게 알려주는 함수 호출
			DeviceContext->VSSetConstantBuffers(0, 1, &constantBuffer);
		}
	}


	// vertexBuffer가 고정된다는 가정하에... IASetVertexBuffers 까지 세팅
	void CreateVertexBuffer(FVertexSimple* vertices, UINT bytewidth)
	{
		D3D11_BUFFER_DESC vertexbufferdesc = {};
		vertexbufferdesc.ByteWidth = bytewidth;
		vertexbufferdesc.Usage = D3D11_USAGE_IMMUTABLE; // will never be updated;
		vertexbufferdesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

		D3D11_SUBRESOURCE_DATA vertexbufferSRD = { vertices };


		UINT offset = 0;
		Device->CreateBuffer(&vertexbufferdesc, &vertexbufferSRD, &vertexBuffer);
		DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &Stride, &offset);

	}


	//constant buffer 크기 할당
	void CreateConstantBuffer()
	{
		D3D11_BUFFER_DESC constantbufferdesc = {};
		constantbufferdesc.ByteWidth = sizeof(FConstants) + 0xf & 0xfffffff0; // ensure constant buffer size is multiple of 16 bytes
		constantbufferdesc.Usage = D3D11_USAGE_DYNAMIC;// will be updated from CPU every frame
		constantbufferdesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
		constantbufferdesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

		Device->CreateBuffer(&constantbufferdesc, nullptr, &constantBuffer);

	}

	//void UpdateConstant(FVector& Offset)
	//{

	//	if (constantBuffer) {
	//		D3D11_MAPPED_SUBRESOURCE constantbufferMSR;

	//		DeviceContext->Map(constantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &constantbufferMSR); // update constant buffer every frame

	//		FConstants* constants = static_cast<FConstants*>(constantbufferMSR.pData);
	//		{
	//			constants->offset = Offset;

	//		}
	//		DeviceContext->Unmap(constantBuffer, 0);
	//	}

	//}

	void UpdateConstant(DirectX::XMMATRIX& ref)
	{

		if (constantBuffer)
		{
			D3D11_MAPPED_SUBRESOURCE constantbufferMSR;
			DeviceContext->Map(constantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &constantbufferMSR);

			FConstants* constants = static_cast<FConstants*>(constantbufferMSR.pData);
			{
				constants->world = ref; // transpose matrix copy
			}

			DeviceContext->Unmap(constantBuffer,0 );

		}

	}
	void CreateIndexBuffer(UINT* indices, UINT count)
	{
		D3D11_BUFFER_DESC indexBufferDesc = {};
		indexBufferDesc.Usage = D3D11_USAGE_IMMUTABLE;
		indexBufferDesc.ByteWidth = sizeof(UINT) * count; // UINT 크기 * 개수
		indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER; // ★중요: 인덱스 버퍼로 바인딩
		indexBufferDesc.CPUAccessFlags = 0;

		D3D11_SUBRESOURCE_DATA initData = {};
		initData.pSysMem = indices;

		Device->CreateBuffer(&indexBufferDesc, &initData, &indexBuffer);

	}


	void RenderPrimitive(UINT numIndices)
	{
		// 정점 8개로 36개의 인덱스를 참조하여 그림
		DeviceContext->DrawIndexed(numIndices, 0, 0);
	}


	// 래스터라이저 상태 해제하기
	void ReleaseRasterizerState()
	{
		if (RasterizerState)
		{
			RasterizerState->Release();
			RasterizerState = nullptr;
		}
	}
	void Release()
	{

		// 렌더 타겟 초기화 -> RenderTarget으로 사용할 대상의 연결을 모두 끊고 초기화 하기 위함
		DeviceContext->OMSetRenderTargets(0, nullptr, nullptr);
		if (vertexBuffer) vertexBuffer->Release();
		if (indexBuffer) indexBuffer->Release(); // 새로 추가된 버퍼 해제
		if (constantBuffer) constantBuffer->Release();
		ReleaseFrameBuffer();
		ReleaseDeviceAndSwapChain();
	}
	void ReleaseShader()
	{
		if (SimpleInputLayout)
		{
			SimpleInputLayout->Release();
			SimpleInputLayout = nullptr;
		}

		if (SimplePixelShader)
		{
			SimplePixelShader->Release();
			SimplePixelShader = nullptr;
		}

		if (SimpleVertexShader)
		{
			SimpleVertexShader->Release();
			SimpleVertexShader = nullptr;
		}
	}


	ID3D11Device* getDevice()
	{
		return Device;
	}

	ID3D11DeviceContext* getDeviceContext()
	{
		return DeviceContext;
	}
};