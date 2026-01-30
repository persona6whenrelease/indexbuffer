struct VS_INPUT
{
    float4 position : POSITION; // Input poisition from vertex buffer
    float4 color : COLOR; // Input color from vertex buffer
};

struct PS_INPUT
{
    float4 position : SV_POSITION; // Transformed position to pass to the pixel shader
    float4 color : COLOR; // Color to pass to the pixel shader
};

cbuffer constants : register(b0)
{
    matrix world;
}


// vertex shader 단계
PS_INPUT mainVS(VS_INPUT input)
{
    PS_INPUT output;
    
   
    // 상수 버퍼를 통해 넘겨받은 offset을 더해서 position을 바꿈
    // instancePos를 통해서 여러개 찍음
    
    
    // SRT 순서 지키기 위해 vertex resource에 rotation 먼저 돌림
    output.position = mul(input.position, world);

    // pass the color to the pixel shader
    output.color = input.color;
    
    return output;
}


// pixel shader 
float4 mainPS(PS_INPUT input) : SV_TARGET
{
    //output the color directly
    return input.color;
}

/*

시맨틱 : GPU한테 데이터가 뭔지 알려주기 위한 index

: SV_TARGET  시스템이 사용할 화면상 좌표값   

: POSITION 위치 정보라는 표시

: COLOR 색깔 정보라는 표시



*/