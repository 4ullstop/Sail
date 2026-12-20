struct VS_INPUT
{
	float3 vPos : POSITION;
	float3 vColor : COLOR0;
	float2 texCoord : TEXCOORD;
};

struct VS_OUTPUT
{
	float4 position : SV_POSITION;
	float4 cameraPosition : POSITION0;
	float4 color : COLOR0;
	float3 worldPos : TEXCOORD1;
	float2 texCoord : TEXCOORD0;
};

cbuffer ModelViewProjectionConstantBuffer : register(b0)
{
	matrix mWorld;
	matrix view;
	matrix projection;
	float4 cameraPosition;
}

cbuffer ModelWorldBuffer : register(b1)
{
	float4x4 modelWorld;
}

Texture2D heightMap : register(t0);
SamplerState heightMapSampler : register(s0);

VS_OUTPUT main (VS_INPUT input)
{
	VS_OUTPUT output;
	
	float y = heightMap.SampleLevel(heightMapSampler, input.texCoord, 0.0).y;
	
	float4 pos = float4(input.vPos, 1.0f);
	output.worldPos = mul(float4(input.vPos, 1.0f), modelWorld).xyz;
	pos.y += y * 10.0f;

	pos = mul(pos, modelWorld);
	pos = mul(pos, view);
	pos = mul(pos, projection);

	output.position = pos;
	output.color = float4(input.vColor, 1.0f);
	output.texCoord = input.texCoord;
	output.cameraPosition = cameraPosition;
	
	return(output);
}
