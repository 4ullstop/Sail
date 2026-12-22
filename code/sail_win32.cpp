
#define MAXLINECOUNT 16

#define OBJECT_COUNT 17
#define TEXTURE_COUNT 25
#define SCREEN_SPACE_TEXTURE_COUNT 20

#include "sail_win32.h"
#include "resource.h"

global_variable r32 screenWidth = 1280;
global_variable r32 screenHeight = 720;



#include <windows.h>
#include <stdio.h>

#include "D:/ExternalCustomAPIs/FileReader/file_reader.h"
#include "D:/ExternalCustomAPIs/FileReader/file_reader.cpp"

#include "D:/ExternalCustomAPIs/Win32/code/win32_framework_dll_include.h"


#include <DirectXMath.h>

#include <d3d11_2.h>
#include <dxgi1_6.h>
#include <xinput.h>

/*
  watch:
https://www.youtube.com/watch?v=IRK8h67ol7Q&pp=ugUEEgJlbg%3D%3D
 */

internal void
HRBox(HRESULT hr, char* message)
{
    if (hr != S_OK)
    {
	char buffer[256];
	DWORD lastError = GetLastError();
	sprintf_s(buffer, sizeof(buffer), "%s HR:%i\n", message, lastError);
	MessageBox(NULL, buffer, NULL, MB_ABORTRETRYIGNORE);
    }
}

internal void
HRBox(HRESULT hr, char* message, DWORD lastError)
{
    if (hr != S_OK)
    {
	char buffer[256];
	sprintf_s(buffer, sizeof(buffer), "%s HR:%i\n", message, lastError);
	MessageBox(NULL, buffer, NULL, MB_ABORTRETRYIGNORE);
    }
}

internal r32
RandomFloatInRange(r32 min, r32 max)
{
    r32 result = ((r32)rand() / (r32)RAND_MAX) * (max - min) + min;
    return(result);
}

global_variable ID3D11Device* d3dDevice;
global_variable ID3D11DeviceContext* context;
global_variable IDXGISwapChain1* swapChain;
global_variable ID3D11Texture2D* backBuffer;
global_variable ID3D11RenderTargetView* renderTargetView;
global_variable ID3D11DepthStencilView* depthStencilView;
global_variable ID3D11Texture2D* depthStencil;
global_variable D3D11_TEXTURE2D_DESC bbDesc;
global_variable D3D11_VIEWPORT viewport;

global_variable ID3D11DepthStencilState* default3DDepthState;

global_variable ID3D11Texture2D* postProcessTexture;
global_variable ID3D11ShaderResourceView* postProcessSRV;
global_variable ID3D11Texture2D* postProcessDepthStencil;
global_variable ID3D11DepthStencilView* postProcessDepthStencilView;
global_variable ID3D11RenderTargetView* postProcessRTV;
global_variable ID3D11SamplerState* postProcessSamplerState;
global_variable ID3D11ShaderResourceView* ppDepthSRV;
global_variable ID3D11Texture2D* terrainTexture;
global_variable ID3D11ShaderResourceView* terrainSRV;

global_variable ID3D11SamplerState* textureSamplerState;
global_variable ID3D11SamplerState* uiTextureSamplerState;
global_variable ID3D11SamplerState* terrainSamplerState;


global_variable ID3D11DepthStencilState* disableDepthState;
global_variable ID3D11BlendState* alphaBlendState;
global_variable ID3D11Buffer* uiIndexBuffer;
global_variable ID3D11Buffer* uiVertexBuffer;

global_variable memory_pool_dll_code memoryPoolCode;
global_variable win32_arenas* programArenas;

global_variable game_framework_dll_code gameFrameworkCode;
global_variable win32_framework_dll_code win32Code;
global_variable parse_obj_data_code parseObjCode;

global_variable v2 aspect = v2{(r32)1.7075098752975464, (r32)0.960474312305450};

global_variable thread_context blankThread;

global_variable program_state programState;
global_variable i64 perfCountFrequency;


global_variable r32 deltaTime;
#include "object_asset.cpp"

/*
  UI Line segments
 */
internal DirectX::XMFLOAT2
FromV2ToXMFLOAT2(v2 v)
{
    DirectX::XMFLOAT2 result = {};
    result.x = v.x;
    result.y = v.y;

    return(result);
}

internal v2
NDCToPixel(v2 a)
{
    v2 screenRes = {screenWidth, screenHeight};
    v2 result = (a + 1.0f);
    result = result * 0.5f;
    result = result * screenRes;
    return(result);
}

internal void
CreateNewSegmentBuffer(ID3D11Buffer* location, ui_lines* inLine, v4 color)
{
    line_segment_constant_buffer newLine = {};
    newLine.a = FromV2ToXMFLOAT2(inLine->a);
    newLine.b = FromV2ToXMFLOAT2(inLine->b);
    DirectX::XMVECTOR rgbtV = DirectX::XMVectorSet(color.x, color.y, color.z, color.w);
    DirectX::XMStoreFloat4(&newLine.colorThick, rgbtV);
    context->UpdateSubresource(location, 0, nullptr, &newLine, 0, 0);
    
}

internal void
UpdateLineSegmentUI(sail_constant_buffers* cbs, game_state* gameState)
{
    //call updatesubresource
    //but when call??? who was phone????
    hud* gameHUD = gameState->gameHUD;
    if (gameHUD->numOfDrawnLines > gameHUD->prevNumOfDrawnLines)
    {
	ui_lines* uiLine = &gameHUD->lines[gameHUD->prevNumOfDrawnLines];

	v4 yellow = {1.0f, 1.0f, 0.0f, 3.0f};
	CreateNewSegmentBuffer(cbs->lineSegmentBuffers[gameHUD->prevNumOfDrawnLines], uiLine, yellow);

	

	gameHUD->prevNumOfDrawnLines = gameHUD->numOfDrawnLines;
    }



    for (i32 i = 0, k = 0; i < HEALTHBARCOUNT * 2; i++)
    {
	ID3D11Buffer* healthBarBuffer = cbs->healthBarBuffers[i];
	v4 barColor = {};
	r32 healthBarLen = 1.0f;
	ui_lines tempLine = {};

	health cHealth = *gameState->allHealthBars[k];	
	if (i % 2 == 1)
	{
	    //using acutal health bars

	    cHealth = *gameState->allHealthBars[k];
	    r32 r = 1.0f - cHealth.healthPercentage;
	    r32 g = cHealth.healthPercentage;
	    barColor = {r, g, 0.0f, 5.0f};

	    
	    v2 start = {(cHealth.healthBarLocation.x + cHealth.minHealth) * healthBarLen, cHealth.healthBarLocation.y};
	    v2 end = {(cHealth.healthBarLocation.x + cHealth.currentHealth) * healthBarLen, cHealth.healthBarLocation.y};
	    tempLine.a = start;
	    tempLine.b = end;
	    CreateNewSegmentBuffer(healthBarBuffer, &tempLine, barColor);
	    k++;	    
	}
	else
	{
	    //making the background for the health bars
	    barColor = {0.0f, 0.0f, 0.0f, 10.0f};

	    v2 start = {(cHealth.healthBarLocation.x + cHealth.minHealth) * healthBarLen, cHealth.healthBarLocation.y};
	    v2 end = {(cHealth.healthBarLocation.x + cHealth.maxHealth) * healthBarLen, cHealth.healthBarLocation.y};
	    tempLine.a = start;
	    tempLine.b = end;
	    CreateNewSegmentBuffer(healthBarBuffer, &tempLine, barColor);	    
	}
	//compute health bar info for a and b	


    }
}

internal void
CreateLineSegmentConstantBuffers(sail_constant_buffers* cbs)
{
    HRESULT hr = {};
    
    for (i32 i = 0; i < MAXLINECOUNT; i++)
    {
	D3D11_BUFFER_DESC lineDesc = {};
	lineDesc.Usage = D3D11_USAGE_DEFAULT;
	lineDesc.ByteWidth = sizeof(line_segment_constant_buffer);
	lineDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	lineDesc.CPUAccessFlags = 0;

	hr = d3dDevice->CreateBuffer(&lineDesc, nullptr, &cbs->lineSegmentBuffers[i]);
	
    }

    for (i32 i = 0; i < HEALTHBARCOUNT2; i++)
    {
	D3D11_BUFFER_DESC lineDesc = {};
	lineDesc.Usage = D3D11_USAGE_DEFAULT;
	lineDesc.ByteWidth = sizeof(line_segment_constant_buffer);
	lineDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	lineDesc.CPUAccessFlags = 0;

	hr = d3dDevice->CreateBuffer(&lineDesc, nullptr, &cbs->healthBarBuffers[i]);
    }
}


/*
  Ocean buffer stuffs that should be in game code at some point when you get to it
 */

struct game_vertex_pos_color
{
    v3 pos;
    v3 color;
    v2 texCoord;
};

internal grid_buffers
CreateGridBuffers(win32_grid* inGrid, grid* gameGrid)
{
    grid_buffers result = {};
    HRESULT hr = {};

    D3D11_BUFFER_DESC gridDesc = {};
    gridDesc.Usage = D3D11_USAGE_DEFAULT;
    gridDesc.ByteWidth = sizeof(vertex_position_color) * gameGrid->resolution;
    gridDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    gridDesc.MiscFlags = 0;
    gridDesc.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA vertData = {};
    ZeroMemory(&vertData, sizeof(D3D11_SUBRESOURCE_DATA));
    vertData.pSysMem = inGrid->verts;
    vertData.SysMemPitch = 0;
    vertData.SysMemSlicePitch = 0;

    hr = d3dDevice->CreateBuffer(&gridDesc,
				 &vertData,
				 &result.vertBuffer);

    CD3D11_BUFFER_DESC indexDesc(
	sizeof(u32) * gameGrid->indexCount,
	D3D11_BIND_INDEX_BUFFER);

    result.indexCount = gameGrid->indexCount;
    D3D11_SUBRESOURCE_DATA indexData;
    ZeroMemory(&indexData, sizeof(D3D11_SUBRESOURCE_DATA));
    indexData.pSysMem = inGrid->indices;
    indexData.SysMemPitch = 0;
    indexData.SysMemSlicePitch = 0;

    hr = d3dDevice->CreateBuffer(&indexDesc,
				 &indexData,
				 &result.indexBuffer);

    D3D11_BUFFER_DESC updateDesc = {};
    updateDesc.Usage = D3D11_USAGE_DYNAMIC;
    updateDesc.ByteWidth = sizeof(object_constants);
    updateDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    updateDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    
    hr = d3dDevice->CreateBuffer(&updateDesc, NULL, &result.updateBuffer);

    return(result);
}

internal ocean_buffers
CreateOceanBuffers(ocean* oceanGrid)
{
    ocean_buffers buffers = {};

    HRESULT hr = {};

    buffers.gridBuffers = CreateGridBuffers(&oceanGrid->win32Grid, &oceanGrid->gameOcean->planeGrid);

    D3D11_BUFFER_DESC dDesc = {};
    dDesc.Usage = D3D11_USAGE_DYNAMIC;
    dDesc.ByteWidth = sizeof(ocean_update);
    dDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    dDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    hr = d3dDevice->CreateBuffer(&dDesc, NULL, &buffers.oceanUpdateBuffer); 

    D3D11_BUFFER_DESC cbDesc = {};
    cbDesc.Usage = D3D11_USAGE_DEFAULT;
    cbDesc.ByteWidth = sizeof(ocean_sine_constant);
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = 0;

    i32 rows = 4;
    i32 columns = 4;
    
    for (i32 i = 0; i < rows; i++)
    {
	for (i32 j = 0; j < columns; j++)
	{
	    i32 index = (i * columns) + j;
	    buffers.oceanSC.amp[i][j] = oceanGrid->gameOcean->amplitudes[index];
	    buffers.oceanSC.frequency[i][j] = oceanGrid->gameOcean->frequencies[index];
	    buffers.oceanSC.phase[i][j] = oceanGrid->gameOcean->phases[index];
	    buffers.oceanSC.directions[i][j] = oceanGrid->gameOcean->directions[index];
	}

    }

    D3D11_SUBRESOURCE_DATA sineConstantData;
    ZeroMemory(&sineConstantData, sizeof(D3D11_SUBRESOURCE_DATA));
    sineConstantData.pSysMem = &buffers.oceanSC;
    sineConstantData.SysMemPitch = 0;
    sineConstantData.SysMemSlicePitch = 0;
    
    hr = d3dDevice->CreateBuffer(&cbDesc, &sineConstantData, &buffers.oceanSineConstants);
    

    
    return(buffers);
}

internal win32_grid
CreateGrid(grid* inGrid, memory_arena* arena)
{
    win32_grid result = {};
    
    r32 dx = inGrid->width / inGrid->sliceWidth;
    r32 dz = inGrid->length / inGrid->sliceLength;
    r32 halfWidth = inGrid->width / 2.0f;
    r32 halfLength = inGrid->length / 2.0f;
    
    result.verts =
	(vertex_position_color*)memoryPoolCode.PushArraySized(arena, sizeof(vertex_position_color) * inGrid->resolution);

    
    for (u32 z = 0, i = 0; z < inGrid->vertexCountZ; ++z)
    {
	r32 zPos = halfLength - (z * dz);
	for (u32 x = 0; x < inGrid->vertexCountX; ++x)
	{
	    r32 xPos = -halfWidth + (x * dx);
	    vertex_position_color v;
	    v.pos = {xPos, 0.0f, zPos};
	    v.color = {0.2f, 0.2f, 0.8f};
	    v.texCoord = {(r32)x / inGrid->sliceWidth, (r32)z / inGrid->sliceLength};
	    result.verts[i++] = v;
	}
    }

    u32 totalQuadCount = inGrid->sliceWidth * inGrid->sliceLength;
    u32 totalIndexCount = totalQuadCount * 6;
    result.indices = (u32*)memoryPoolCode.PushArraySized(arena, sizeof(u32) * totalIndexCount);

    u32 indexOffset = 0;
    for (u32 z = 0; z < inGrid->sliceLength; ++z)
    {
	for (u32 x = 0; x < inGrid->sliceWidth; ++x)
	{
	    u32 topLeft = (u32)(z * inGrid->vertexCountX) + x;
	    u32 topRight = topLeft + 1;
	    u32 bottomLeft = (u32)((z + 1) * inGrid->vertexCountX) + x;
	    u32 bottomRight = bottomLeft + 1;

	    result.indices[indexOffset++] = topLeft;
	    result.indices[indexOffset++] = bottomLeft;
	    result.indices[indexOffset++] = topRight;

	    result.indices[indexOffset++] = topRight;
	    result.indices[indexOffset++] = bottomLeft;
	    result.indices[indexOffset++] = bottomRight;

	}
    }

    inGrid->indexCount = totalIndexCount;
    result.modelMat = inGrid->modelMat;
    return(result);
}

/*
https://www.youtube.com/watch?v=PH9q0HNBjT4
  */
inline LARGE_INTEGER
Sail32GetWallClock(void)
{
    LARGE_INTEGER result = {};
    QueryPerformanceCounter(&result);
    return(result);
}

internal r32
Sail32GetSecondsElapsed(LARGE_INTEGER start, LARGE_INTEGER end)
{
    r32 result = ((r32)(end.QuadPart - start.QuadPart) / (r32)perfCountFrequency);
    return(result);
}

internal void
DXTestViewAndPerspective(dx_camera* camera)
{

    DirectX::XMMATRIX startingViewMatrix = DirectX::XMMatrixTranspose(DirectX::XMMatrixLookAtRH(camera->startEye,
												camera->startAt,
												camera->startUp));

    
    DirectX::XMStoreFloat4x4(&camera->constantBufferData.view, startingViewMatrix);

    camera->fovY = 2.0f * (r32)(atan(tan(DirectX::XMConvertToRadians(70) * 0.5f)) / aspect.y);

    camera->constantBufferData.world = {};
    
    DirectX::XMStoreFloat4x4(
	&camera->constantBufferData.projection,
	DirectX::XMMatrixTranspose(
	    DirectX::XMMatrixPerspectiveFovRH(
		camera->fovY,
		aspect.x,
		0.01f,
		1000.0f)
	    )
	);

}


internal void
DXUpdateCam(dx_camera* camera)
{
    camera->front =
	{
	    (r32)(cos(camera->pitch) * sin(camera->yaw)),
	    (r32)(sin(camera->pitch)),
	    (r32)(cos(camera->yaw) * cos(camera->pitch)),	    	    
	};

    //Normalize the magnitude

    camera->front = DirectX::XMVector3Normalize(camera->front);

    camera->right = DirectX::XMVector4Normalize(DirectX::XMVector3Cross(camera->front, camera->worldUp));
    camera->up = DirectX::XMVector4Normalize(DirectX::XMVector3Cross(camera->right, camera->front));

    //Update our view matrix
    DirectX::XMStoreFloat4x4(
	&camera->constantBufferData.view,
	DirectX::XMMatrixTranspose(
	    DirectX::XMMatrixLookAtRH(
		camera->position,
		DirectX::XMVectorAdd(camera->front, camera->position),
		camera->up)
	    )
	);
    camera->constantBufferData.cameraPosition = camera->position;
}

LRESULT CALLBACK Win32MainWindowProc(HWND hwnd,
				     UINT uMsg,
				     WPARAM wParam,
				     LPARAM lParam)
{
    LRESULT result = 0;
    switch(uMsg)
    {
    case WM_ACTIVATEAPP:
    {
	OutputDebugString("App activated\n");
    } break;
    case WM_CLOSE:
    case WM_DESTROY:
    case WM_QUIT:
    {
	programState.running = false;
    } break;
    default:
    {
	result = DefWindowProc(hwnd, uMsg, wParam, lParam);
    } break;
    }

    return(result);
}



internal void
CreateShaders(shaders* gameShaders)
{
    HRESULT hr = {};

    FILE* vShader, *pShader;
    BYTE* bytes = 0;

    size_t destSize = 4096;
    size_t bytesRead = 0;

    bytes = (BYTE*)memoryPoolCode.PushStruct(&programArenas->InitArena, sizeof(bytes));

    debug_read_file_result fileResult = DEBUGPlatformReadEntireFile(&blankThread, "../build/vs.cso");

    bytes = (BYTE*)fileResult.contents;
    hr = d3dDevice->CreateVertexShader(fileResult.contents,
				       fileResult.contentsSize,
				       nullptr,
				       &gameShaders->vertexShader);

    D3D11_INPUT_ELEMENT_DESC iaDesc[] =
    {
	{
	    "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,
	    0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0
	},
	{
	    "COLOR", 0, DXGI_FORMAT_R32G32B32_FLOAT,
	    0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0
	},

	{
	    "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,
	    0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0
	},
    };

    hr = d3dDevice->CreateInputLayout(
	iaDesc,
	ArrayCount(iaDesc),
	bytes,
	fileResult.contentsSize,
	&gameShaders->vertexInputLayout);
    
    
    debug_read_file_result pixelShaderResult = DEBUGPlatformReadEntireFile(&blankThread, "../build/ps.cso");

    bytes = (BYTE*)pixelShaderResult.contents;
    hr = d3dDevice->CreatePixelShader(
	pixelShaderResult.contents,
	pixelShaderResult.contentsSize,
	nullptr,
	&gameShaders->pixelShader);

    //Standard constant buffer
    CD3D11_BUFFER_DESC cbDesc(
	sizeof(constant_buffer_struct),
	D3D11_BIND_CONSTANT_BUFFER);

    hr = d3dDevice->CreateBuffer(
	&cbDesc,
	nullptr,
	&gameShaders->vsConstantBuffer);


    /*
      2D shaders
     */

    debug_read_file_result uiVsResult = DEBUGPlatformReadEntireFile(&blankThread, "../build/ui_vs.cso");
    bytes = (BYTE*)uiVsResult.contents;
    hr = d3dDevice->CreateVertexShader(uiVsResult.contents,
				       uiVsResult.contentsSize,
				       nullptr,
				       &gameShaders->uiVertexShader);

    D3D11_INPUT_ELEMENT_DESC uiIaDesc[] =
    {
	{
	    "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,
	    0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0
	},

	{
	    "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,
	    0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0
	},
    };

    hr = d3dDevice->CreateInputLayout(
	uiIaDesc,
	ArrayCount(uiIaDesc),
	bytes,
	uiVsResult.contentsSize,
	&gameShaders->uiInputLayout);


    debug_read_file_result uiPixelShaderResult = DEBUGPlatformReadEntireFile(&blankThread, "../build/ui_ps.cso");
    bytes = (BYTE*)uiPixelShaderResult.contents;
    hr = d3dDevice->CreatePixelShader(
	uiPixelShaderResult.contents,
	uiPixelShaderResult.contentsSize,
	nullptr,
	&gameShaders->uiPixelShader);

    debug_read_file_result oceanVSResult = DEBUGPlatformReadEntireFile(&blankThread, "../build/ocean_vs.cso");
    bytes = (BYTE*)oceanVSResult.contents;
    hr = d3dDevice->CreateVertexShader(oceanVSResult.contents,
				       oceanVSResult.contentsSize,
				       nullptr,
				       &gameShaders->oceanVSShader);

    D3D11_INPUT_ELEMENT_DESC oceanIADesc[] =
    {
	{
	    "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,
	    0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0
	},
	{
	    "COLOR", 0, DXGI_FORMAT_R32G32B32_FLOAT,
	    0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0
	},
	{
	    "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,
	    0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0
	},
    };

    hr = d3dDevice->CreateInputLayout(oceanIADesc,
				      ArrayCount(oceanIADesc),
				      bytes,
				      oceanVSResult.contentsSize,
				      &gameShaders->oceanInputLayout);
    
    debug_read_file_result oceanPSResult = DEBUGPlatformReadEntireFile(&blankThread, "../build/ocean_ps.cso");
    bytes = (BYTE*)oceanPSResult.contents;
    hr = d3dDevice->CreatePixelShader(oceanPSResult.contents,
				      oceanPSResult.contentsSize,
				      nullptr,
				      &gameShaders->oceanPSShader);

    debug_read_file_result ppVSResult = DEBUGPlatformReadEntireFile(&blankThread, "../build/pp_vs.cso");
    bytes = (BYTE*)ppVSResult.contents;
    hr = d3dDevice->CreateVertexShader(ppVSResult.contents,
				       ppVSResult.contentsSize,
				       nullptr,
				       &gameShaders->ppVS);
    D3D11_INPUT_ELEMENT_DESC ppDesc[] =
    {
	{
	    "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,
	    0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0
	},
	{
	    "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,
	    0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0
	},
    };

    hr = d3dDevice->CreateInputLayout(ppDesc,
				      ArrayCount(ppDesc),
				      bytes,
				      ppVSResult.contentsSize,
				      &gameShaders->ppIALayout);


    
    
    debug_read_file_result ppPSResult = DEBUGPlatformReadEntireFile(&blankThread, "../build/pp_ps.cso");
    bytes = (BYTE*)ppPSResult.contents;
    hr = d3dDevice->CreatePixelShader(ppPSResult.contents,
				      ppPSResult.contentsSize,
				      nullptr,
				      &gameShaders->ppPS);


    debug_read_file_result lineShaderPixelResult = DEBUGPlatformReadEntireFile(&blankThread, "../build/line_shader_ps.cso");

    bytes = (BYTE*)lineShaderPixelResult.contents;
    hr = d3dDevice->CreatePixelShader(lineShaderPixelResult.contents,
				      lineShaderPixelResult.contentsSize,
				      nullptr,
				      &gameShaders->linePixelShader);
    
    
    debug_read_file_result terrainShaderResult = DEBUGPlatformReadEntireFile(&blankThread, "../build/terrain_vs.cso");
    bytes = (BYTE*)terrainShaderResult.contents;
    hr = d3dDevice->CreateVertexShader(terrainShaderResult.contents,
				       terrainShaderResult.contentsSize,
				       nullptr,
				       &gameShaders->terrainVertexShader);
}

internal draw_buffers*
GetDrawBuffersFromSpawnable(win32_spawnable_objs* win32Objs, spawned_obj_info* info)
{
    draw_buffers* result = 0;
    result = &win32Objs->objDrawnBuffers[info->type];
    return(result);
}

internal uv_offset_result
UVOffsetForCharacter(char character, atlas_info* textAtlas)
{
    uv_offset_result result = {};

    i32 ch = (i32)character;

    i32 textureIndex = 0;

    if (ch >= 65)
    {
	textureIndex = MapValue(textAtlas->asciiCharRange, textAtlas->charRange, ch);
	textureIndex--;
    }
    else
    {
	textureIndex = MapValue(textAtlas->asciiNumRange, textAtlas->numRange, ch);
	textureIndex--;
    }
    //yea ik this is slimey but idc
    if (ch == 64)
    {
	textureIndex = 27;
    }

    Assert(textAtlas->refWidth == textAtlas->refHeight); //rn too lazy this should be the case all times
    Assert(textAtlas->width == textAtlas->height);
    i32 lw = textAtlas->refWidth;
    //these values are currently retrieved in the 1d space, when it should be according to 2d space

    i32 col = textureIndex % textAtlas->columns;
    i32 row = textureIndex / textAtlas->columns;

    i32 lowU = col * lw;
    i32 highU = (col + 1) * lw;
    i32 lowV = row * lw;
    i32 highV = (row + 1) * lw;

    v2 lowUV = v2{((r32)lowU / (r32)textAtlas->width), ((r32)lowV / (r32)textAtlas->height)};
    v2 highUV = v2{((r32)highU / (r32)textAtlas->width), ((r32)highV / (r32)textAtlas->height)};



    //This is still wrong, consider trying to actually make it in the 256 x 256 range as oppposed to cheating 

    
    result.lowUV = lowUV;
    result.highUV = highUV;
    return(result);
}

internal void
AssignNewUVS(ui_vertex* result, uv_offset_result uv, r32 newOffset, ui_vertex* og)
{
    result[0].position[0] = og[0].position[0] + newOffset;
//    result[0].position[1] = og[0].position[1];

    result[1].position[0] = og[1].position[0] + newOffset;
//    result[1].position[1] = og[1].position[1];

    result[2].position[0] = og[2].position[0] + newOffset;
//    result[2].position[1] = og[2].position[1];

    result[3].position[0] = og[3].position[0] + newOffset;
//    result[3].position[1] = og[3].position[1]

    result[0].uv[0] = uv.lowUV.x;
    result[0].uv[1] = uv.lowUV.y;

    result[1].uv[0] = uv.highUV.x;
    result[1].uv[1] = uv.lowUV.y;

    result[2].uv[0] = uv.lowUV.x;
    result[2].uv[1] = uv.highUV.y;

    result[3].uv[0] = uv.highUV.x;
    result[3].uv[1] = uv.highUV.y;
}


/*
  In reality, we should only use one texture for text, the texture atlas,
  There doesn't need to be a separate texture per text object unless we are like changing the
  font or something, this way I don't need 30 different texture atlases for different text elements, we just
  reference one
 */
internal void
RenderText2D(texture_buffers* texture, ui_update* uiInfo, hud* gameHUD, shaders* shader)
{
    for (i32 i = 0; i < uiInfo->textElement.numOfCharacters; i++)
    {
	context->OMSetDepthStencilState(disableDepthState, 0);
	context->OMSetBlendState(alphaBlendState, NULL, 0xFFFFFFFF);

	context->VSSetShader(shader->uiVertexShader, nullptr, 0);
	context->IASetInputLayout(shader->uiInputLayout);	
	context->PSSetShader(shader->uiPixelShader, nullptr, 0);
	context->PSSetShaderResources(0, 1, &texture->textureResourceView);
	context->PSSetSamplers(0, 1, &uiTextureSamplerState);

	context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	

	uv_offset_result uv = UVOffsetForCharacter(uiInfo->textElement.str[i], &gameHUD->textAtlas);

//	r32 textSpacing = -10.8f;
	r32 offsetPos = (r32)((i * (gameHUD->textAtlas.refWidth + uiInfo->textElement.textSpacing)) / screenWidth);
	AssignNewUVS(uiInfo->ndcInfo, uv, offsetPos, uiInfo->ndcBaseInfo);

	for (i32 j = 0; j < 4; j++)
	{
	    for (i32 k = 0; k < 2; k++)
	    {
		texture->uiVertexBufferData[j].uv[k] = uiInfo->ndcInfo[j].uv[k];
		texture->uiVertexBufferData[j].position[k] = uiInfo->ndcInfo[j].position[k];
	    }
	}
	context->UpdateSubresource(texture->uiVertexBuffer, 0, nullptr, texture->uiVertexBufferData, 0, 0);
	UINT stride = sizeof(ui_vertex);
	UINT offset = 0;

	
	context->IASetVertexBuffers(0, 1, &texture->uiVertexBuffer, &stride, &offset);
	context->IASetIndexBuffer(uiIndexBuffer, DXGI_FORMAT_R16_UINT, 0);

	context->DrawIndexed(6, 0, 0);
    }
}

internal void
RenderLineSegments(sail_constant_buffers* cbs, shaders* shader, game_state* gameState)
{
    hud* gameHUD = gameState->gameHUD;
    UINT stride = sizeof(ui_vertex);
    UINT offset = 0;

    //move this back to under if statement when health bars are done w/ testing
    UpdateLineSegmentUI(cbs, gameState);    
    if (!gameHUD->menuVisible)
    {
	//Updating course line segements

	for (i32 i = 0; i < gameHUD->numOfDrawnLines; i++)
	{
	    context->OMSetDepthStencilState(disableDepthState, 0);
	    context->OMSetBlendState(alphaBlendState, NULL, 0xFFFFFFFF);
	
	    context->VSSetShader(shader->uiVertexShader, nullptr, 0);
	    context->IASetInputLayout(shader->uiInputLayout);
	    context->PSSetShader(shader->linePixelShader, nullptr, 0);
	    context->PSSetConstantBuffers(0, 1, &cbs->lineSegmentBuffers[i]);
	
	    //Set index buffer use uiIndexBuffer
	    context->IASetVertexBuffers(0, 1, &uiVertexBuffer, &stride, &offset);
	    context->IASetIndexBuffer(uiIndexBuffer, DXGI_FORMAT_R16_UINT, 0);

	    context->DrawIndexed(6, 0, 0);
	}
	//Updating health bars

    }

    for (i32 i = 0, k = 0; i < HEALTHBARCOUNT * 2; i++)
    {

	if (gameState->allHealthBars[k]->hideHealthBar == false)
	{
	    context->OMSetDepthStencilState(disableDepthState, 0);
	    context->OMSetBlendState(alphaBlendState, NULL, 0xFFFFFFFF);
	
	    context->VSSetShader(shader->uiVertexShader, nullptr, 0);
	    context->IASetInputLayout(shader->uiInputLayout);
	    context->PSSetShader(shader->linePixelShader, nullptr, 0);
	    context->PSSetConstantBuffers(0, 1, &cbs->healthBarBuffers[i]);
	
	    //Set index buffer use uiIndexBuffer
	    context->IASetVertexBuffers(0, 1, &uiVertexBuffer, &stride, &offset);
	    context->IASetIndexBuffer(uiIndexBuffer, DXGI_FORMAT_R16_UINT, 0);

	    context->DrawIndexed(6, 0, 0);
	}
	k = i % 2 == 1 ? k + 1 : k;	
    }
}

internal void
Render2DAtlas(game_state* gameState, win32_spawnable_objs* win32Objs, shaders* shader)
{
    hud* gameHUD = gameState->gameHUD;
    texture_buffers* texture = &win32Objs->textureBuffers[tl_icon_atlas_ui - 1];
    for (i32 i = 0; i < ATLASCOUNT; i++)
    {
	//get the atlas
	atlas_info* currentAtlas = gameHUD->allAtlases[i];
	for (i32 f = 0; f < currentAtlas->numOfAtlasElements; f++)
	{
	    ui_update* currentElement = &currentAtlas->elementInfo[f];
	    
	    context->OMSetDepthStencilState(disableDepthState, 0);
	    context->OMSetBlendState(alphaBlendState, NULL, 0xFFFFFFFF);

	    context->VSSetShader(shader->uiVertexShader, nullptr, 0);
	    context->IASetInputLayout(shader->uiInputLayout);	
	    context->PSSetShader(shader->uiPixelShader, nullptr, 0);
	    context->PSSetShaderResources(0, 1, &texture->textureResourceView);
	    context->PSSetSamplers(0, 1, &uiTextureSamplerState);

	    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	    for (i32 j = 0; j < 4; j++)
	    {
		for (i32 k = 0; k < 4; k++)
		{
		    texture->uiVertexBufferData[j].position[k] = currentElement->ndcInfo[j].position[k];
		    texture->uiVertexBufferData[j].uv[k] = currentElement->ndcInfo[j].uv[k];
		}
	    }
	    context->UpdateSubresource(texture->uiVertexBuffer, 0, nullptr, texture->uiVertexBufferData, 0, 0);

	    UINT stride = sizeof(ui_vertex);
	    UINT offset = 0;
	    
	    context->IASetVertexBuffers(0, 1, &texture->uiVertexBuffer, &stride, &offset);
	    context->IASetIndexBuffer(uiIndexBuffer, DXGI_FORMAT_R16_UINT, 0);
	    context->DrawIndexed(6, 0, 0);
	}
    }
}

internal void
Render2D(shaders* shader, win32_spawnable_objs* win32Objs, game_state* gameState, sail_constant_buffers* cbs)
{
    texture_buffers* textTexture = &win32Objs->textureBuffers[tl_wordatlas_ui - 1];

    for (i32 i = 0; i < win32Objs->numOf2DTextures; i++)
    {
	
	texture_buffers* texture = &win32Objs->textureBuffers[win32Objs->screenSpaceLocations[i]];

	if (texture->uiInfo->hidden == false)
	{
	    UINT stride = sizeof(ui_vertex);
	    UINT offset = 0;

	    if (!texture->uiInfo->isText)
	    {
		context->OMSetDepthStencilState(disableDepthState, 0);
		context->OMSetBlendState(alphaBlendState, NULL, 0xFFFFFFFF);

		context->VSSetShader(shader->uiVertexShader, nullptr, 0);
		context->IASetInputLayout(shader->uiInputLayout);	
		context->PSSetShader(shader->uiPixelShader, nullptr, 0);
		context->PSSetShaderResources(0, 1, &texture->textureResourceView);
		context->PSSetSamplers(0, 1, &uiTextureSamplerState);

		context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	

//Perform mapping and unmapping here
		if (texture->uiInfo->wasUpdated)
		{
		    ui_vertex newVerts[4];
//		UIToNDC(texture->uiInfo, newVerts);
		    for (i32 j = 0; j < ArrayCount(newVerts); j++)
		    {
			for (i32 k = 0; k < ArrayCount(newVerts[j].position); k++)
			{

			    texture->uiVertexBufferData[j].position[k] = texture->uiInfo->ndcInfo[j].position[k];
			    texture->uiVertexBufferData[j].uv[k] = texture->uiInfo->ndcInfo[j].uv[k];

			}
		    }

	    
		    context->UpdateSubresource(texture->uiVertexBuffer, 0, nullptr, texture->uiVertexBufferData, 0, 0);
	    
		    texture->uiInfo->wasUpdated = false;
		}

		context->IASetVertexBuffers(0, 1, &texture->uiVertexBuffer, &stride, &offset);
		context->IASetIndexBuffer(uiIndexBuffer, DXGI_FORMAT_R16_UINT, 0);
	
		context->DrawIndexed(6, 0, 0);
	    }
	    else
	    {
		RenderText2D(textTexture, texture->uiInfo, gameState->gameHUD, shader);
	    }
	}
    }
    Render2DAtlas(gameState, win32Objs, shader);
    
    RenderLineSegments(cbs, shader, gameState);
    
    context->OMSetDepthStencilState(nullptr, 0);
    context->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
}

internal void
RenderTerrain(win32_grid* terrainGrid, grid_buffers* terrainBuffers, shaders* shader)
{
    HRESULT hr = {};
    context->VSSetShader(shader->terrainVertexShader, nullptr, 0);
    context->PSSetShader(shader->pixelShader, nullptr, 0);


    context->VSSetConstantBuffers(0, 1, &shader->vsConstantBuffer);
    context->VSSetConstantBuffers(1, 1, &terrainBuffers->updateBuffer);
    context->VSSetShaderResources(0, 1, &terrainSRV);
    context->VSSetSamplers(0, 1, &terrainSamplerState);
    
    UINT stride = sizeof(vertex_position_color);
    UINT offset = 0;

    context->IASetVertexBuffers(0, 1, &terrainBuffers->vertBuffer, &stride, &offset);
    context->IASetIndexBuffer(terrainBuffers->indexBuffer, DXGI_FORMAT_R32_UINT, 0);


    D3D11_MAPPED_SUBRESOURCE mapped;
    hr = context->Map(terrainBuffers->updateBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    object_constants* data = (object_constants*)mapped.pData;
    DirectX::XMMATRIX dxMat = win32Code.Win32FromM4ToXMMATRIX(terrainGrid->modelMat);
    dxMat = DirectX::XMMatrixTranspose(dxMat);
    DirectX::XMStoreFloat4x4(&data->modelMat, dxMat);
    context->Unmap(terrainBuffers->updateBuffer, 0);


    context->DrawIndexed(terrainBuffers->indexCount, 0, 0);
}

internal void
RenderOcean(ocean* oceanGrid, ocean_buffers* oceanBuffers, shaders* shader, sail_constant_buffers* cBuffers, texture_buffers* textures)
{
    HRESULT hr = {};


    oceanGrid->gameOcean->time += 1.0f * deltaTime;
    context->VSSetShader(shader->oceanVSShader,
			 nullptr,
			 0);

    context->PSSetShader(shader->oceanPSShader,
			 nullptr,
			 0);
    
    UINT ostride = sizeof(vertex_position_color);
    UINT ooffset = 0;

    context->IASetVertexBuffers(0, 1, &oceanBuffers->gridBuffers.vertBuffer, &ostride, &ooffset);
    context->IASetIndexBuffer(oceanBuffers->gridBuffers.indexBuffer, DXGI_FORMAT_R32_UINT, 0);

    context->VSSetConstantBuffers(1, 1, &oceanBuffers->oceanUpdateBuffer);
    context->VSSetConstantBuffers(2, 1, &oceanBuffers->oceanSineConstants);
    context->PSSetConstantBuffers(0, 1, &cBuffers->sunBuffer);

    context->PSSetShaderResources(0, 1, &oceanBuffers->cubeMapSRV);
    context->PSSetSamplers(0, 1, &oceanBuffers->cubemapSamplerState);
    

    
    //Perform mapping like with objects above
    D3D11_MAPPED_SUBRESOURCE mapped;
    hr = context->Map(oceanBuffers->oceanUpdateBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    //change object_constants
    ocean_update* data = (ocean_update*)mapped.pData;
    DirectX::XMMATRIX dxMat = win32Code.Win32FromM4ToXMMATRIX(oceanGrid->gameOcean->planeGrid.modelMat);
    dxMat = DirectX::XMMatrixTranspose(dxMat);
    DirectX::XMStoreFloat4x4(&data->modelMat, dxMat);
    data->t = oceanGrid->gameOcean->time;
    context->Unmap(oceanBuffers->oceanUpdateBuffer, 0);

    
    context->DrawIndexed(oceanBuffers->gridBuffers.indexCount,
		       0,
		       0);
}

internal void
Render(game_loaded_objs* gameObjs, win32_spawnable_objs* win32Objs, sail_constant_buffers* cBuffers, shaders* shader, dx_camera* dxCam, ocean_buffers* oceanBuffers, ocean* oceanGrid, global_lighting* sun, game_state* gameState, win32_grid* terrainGrid, grid_buffers* terrainBuffers)
{
    //Normal render setup
    r32 teal[] = {0.098f, 0.439f, 1.000f};

    context->UpdateSubresource(shader->vsConstantBuffer, 0, nullptr, &dxCam->constantBufferData, 0, 0);


    ID3D11SamplerState* nullSampler = nullptr;
    context->PSSetSamplers(0, 1, &nullSampler);    
#if 0
    context->ClearRenderTargetView(renderTargetView,
				   teal);

    context->ClearDepthStencilView(depthStencilView,
				   D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL,
				   1.0f,
				   0);

    context->OMSetRenderTargets(1,
				&renderTargetView,
				depthStencilView);
#else

    context->ClearRenderTargetView(postProcessRTV, teal);
    context->ClearDepthStencilView(depthStencilView, D3D11_CLEAR_DEPTH|D3D11_CLEAR_STENCIL, 1.0f, 0);
    context->OMSetDepthStencilState(default3DDepthState, 0);
    context->OMSetBlendState(nullptr, NULL, 0xFFFFFFFF);    
    context->OMSetRenderTargets(1, &postProcessRTV, depthStencilView);    
#endif    
    

    context->RSSetViewports(1, &viewport);


    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->IASetInputLayout(shader->vertexInputLayout);
    context->VSSetConstantBuffers(0, 1, &shader->vsConstantBuffer);


    context->VSSetShader(shader->vertexShader,
			 nullptr,
			 0);

    context->PSSetShader(shader->pixelShader,
			 nullptr,
			 0);

    ID3D11ShaderResourceView* nullSRV = nullptr;
    context->PSSetShaderResources(2, 1, &nullSRV);
    context->PSSetShaderResources(0, 1, &nullSRV);
    context->PSSetShaderResources(1, 1, &nullSRV);    
    



    listed_memory_node* objNode = (listed_memory_node*)gameObjs->spawnedObjNodes;
    
    HRESULT hr = {};
    for (i32 i = 0; i < gameObjs->spawnedObjMemory->numOfItems; i++)
    {
	Assert(objNode);

	spawned_obj_info* objInfo = (spawned_obj_info*)objNode->data;
	if (objInfo->hidden == false)
	{
	    draw_buffers* drawBuffers = GetDrawBuffersFromSpawnable(win32Objs, objInfo);
	    context->VSSetConstantBuffers(1, 1, &cBuffers->dynamicVBuffer);

	    /*
	      Update vertex position color to have MATERIAL_ID and update InputDescription to include this too
	      Then Create a material Properties to represent the structue of a material,
	      Using MATERIAL_ID passed to the pixel shader, find the material based on a look up using
	      StructedBuffer<MaterialProperties> AllMaterials : register(t0)
	      ^^You need to create this in DX11 code as well, then you need to assign the array per object being rendered
	    */
	
	    UINT stride = sizeof(vertex_position_color);
	    UINT offset = 0;

	    context->IASetVertexBuffers(0, 1, &drawBuffers->vertexBuffer, &stride, &offset);
	    context->IASetIndexBuffer(drawBuffers->indexBuffer, DXGI_FORMAT_R16_UINT, 0);

	
	    D3D11_MAPPED_SUBRESOURCE mapped;
	    hr = context->Map(cBuffers->dynamicVBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
	    object_constants* data = (object_constants*)mapped.pData;

	
	    DirectX::XMMATRIX dxMat = win32Code.Win32FromM4ToXMMATRIX(objInfo->modelMatrix);
	    dxMat = DirectX::XMMatrixTranspose(dxMat);
	
	    DirectX::XMStoreFloat4x4(&data->modelMat, dxMat);
	    context->Unmap(cBuffers->dynamicVBuffer, 0);

	    //determine if there is a texture then load it if there is
	    DirectX::XMVECTOR storedMatData = {};	
	    if (objInfo->textureInfo > 0)
	    {
		context->PSSetShaderResources(2, 1, &win32Objs->textureBuffers[objInfo->textureInfo - 1].textureResourceView);
		context->PSSetSamplers(0, 1, &textureSamplerState);
		storedMatData = DirectX::XMVectorSetY(storedMatData, (r32)1.0f);
	    }
	    if (objInfo->unlit)
	    {
		storedMatData = DirectX::XMVectorSetZ(storedMatData, (r32)1.0f);
	    }
	    context->PSSetConstantBuffers(0, 1, &cBuffers->dynamicPBuffer);
	    context->PSSetConstantBuffers(1, 1, &cBuffers->sunBuffer);
	    hr = context->Map(cBuffers->dynamicPBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
	    material_constants* matData = (material_constants*)mapped.pData;

	    storedMatData = DirectX::XMVectorSetX(storedMatData, (r32)drawBuffers->hasMaterials);
	    DirectX::XMStoreFloat4(&matData->hasMaterials, storedMatData);
	    context->Unmap(cBuffers->dynamicPBuffer, 0);

	    if (drawBuffers->materialBuffer != nullptr)
	    {
		context->PSSetShaderResources(0, 1, &drawBuffers->materialResourceView);
		context->PSSetShaderResources(1, 1, &drawBuffers->materialPropertiesView);
	    }

	
	
	    context->DrawIndexed(
		drawBuffers->indexCount,
		0,
		0);
	}
	objNode = objNode->next;
    }

    //temp ocean rendering code until we make new shaders and such

    RenderTerrain(terrainGrid, terrainBuffers, shader);
    RenderOcean(oceanGrid, oceanBuffers, shader, cBuffers, win32Objs->textureBuffers);


    //Set up our 3D for post processing 

    post_process_transforms_constants ppTransforms = {};
    DirectX::XMMATRIX view = DirectX::XMLoadFloat4x4(&dxCam->constantBufferData.view);
    ppTransforms.invViewProj = DirectX::XMMatrixInverse(NULL, view);
    ppTransforms.cameraWorldPos = dxCam->position;
    ppTransforms.sunDir = sun->lightNormal;
    context->UpdateSubresource(cBuffers->fogTransformsBuffer, 0, nullptr, &ppTransforms, 0, 0);
    
    context->OMSetRenderTargets(0, nullptr, nullptr);

    context->OMSetRenderTargets(1, &renderTargetView, nullptr);

    context->VSSetShader(shader->ppVS, nullptr, 0);
    context->PSSetShader(shader->ppPS, nullptr, 0);

    context->PSSetConstantBuffers(0, 1, &cBuffers->fogBuffer);
    context->PSSetConstantBuffers(1, 1, &cBuffers->fogTransformsBuffer);
    
    ID3D11ShaderResourceView* postProcessSRVs[] = {postProcessSRV, ppDepthSRV};
    context->PSSetShaderResources(0, 2, postProcessSRVs);
    context->PSSetSamplers(0, 1, &postProcessSamplerState);

    context->IASetInputLayout(nullptr);
    context->IASetVertexBuffers(0, 0, nullptr, nullptr, nullptr);
    context->IASetIndexBuffer(nullptr, DXGI_FORMAT_UNKNOWN, 0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    context->Draw(3, 0);


    ID3D11ShaderResourceView* nullSRVs[] = {nullptr, nullptr};
    context->PSSetShaderResources(0, 2, nullSRVs);

    ID3D11Buffer* nullCBs[] = {nullptr, nullptr};
    context->VSSetConstantBuffers(1, 2, nullCBs);
    


    
    
    //Finally render 2d
    Render2D(shader, win32Objs, gameState, cBuffers);

    context->OMSetDepthStencilState(nullptr, 0);
    context->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
    context->PSSetSamplers(0, 1, &textureSamplerState);
}

int CALLBACK WinMain(HINSTANCE hInstance,
		     HINSTANCE hPrevInstance,
		     LPSTR lpCmdLine,
		     int nCmdShow)
{

    /*
      Testing zone
     */
//    CreateOceanGrid();

    
    v4 v = {2.234f, 51.4357893f, 34.12548932f, 2904.239834f};
    DirectX::XMVECTOR xmV = DirectX::XMVectorSet(2.234f, 51.4357893f, 34.12548932f, 2904.239834f);    
#if 0
    //v4

    v4 eQTest = QuaternionFromEuler((r32)DEG2RAD(24.0f), 0.0f, 0.0f);

    DirectX::XMVECTOR eQTestDx = DirectX::XMQuaternionRotationRollPitchYaw((r32)DEG2RAD(24.0f), 0.0f, 0.0f);
#endif

    
    UINT desiredSchedulerMs = 1;
    bool32 sleepIsGranular = (timeBeginPeriod(desiredSchedulerMs) == TIMERR_NOERROR);


//Used modules loading and function loading

    

#if PACKAGE
    char* gameLibraryPath = "../dll/game_framework.dll";
#else    
    char* gameLibraryPath = "D:/ExternalCustomAPIs/Game/dll/game_framework.dll";
#endif
    HMODULE gameFrameworkLibrary = LoadLibrary(gameLibraryPath);
    
    if (gameFrameworkLibrary)
    {
	gameFrameworkCode.GameCreateViewAndPerspective = (game_create_view_and_perspective*)GetProcAddress(gameFrameworkLibrary, "CreateViewAndPerspective");
	gameFrameworkCode.GameUpdateCamera = (game_update_camera*)GetProcAddress(gameFrameworkLibrary, "GameUpdateCamera");
	gameFrameworkCode.GameLoadOBJFiles = (game_load_obj_files*)GetProcAddress(gameFrameworkLibrary, "LoadGameOBJFiles");
	gameFrameworkCode.GameSpawnNewOBJ = (game_spawn_new_obj*)GetProcAddress(gameFrameworkLibrary, "SpawnNewOBJ");
	gameFrameworkCode.GameLoadTextures = (game_load_textures*)GetProcAddress(gameFrameworkLibrary, "LoadGameTextures");
	gameFrameworkCode.GameUpdateUITexture = (game_update_ui_texture*)GetProcAddress(gameFrameworkLibrary, "UpdateUITexture");
	gameFrameworkCode.GameUIToNDC = (game_ui_to_ndc*)GetProcAddress(gameFrameworkLibrary, "UIToNDC");
    }
    else
    {
	MessageBox(NULL, "Game Framework Library Failed", NULL, MB_ABORTRETRYIGNORE);
    }
#if PACKAGE
    char* memoryLibraryPath = "../dll/memory_pools.dll";
#else
    char* memoryLibraryPath = "D:/ExternalCustomAPIs/MemoryPools/dll/memory_pools.dll";
#endif    
    
    HMODULE memoryPoolLibrary = LoadLibrary(memoryLibraryPath);


    //for time being only using the ones I need, remember to initialize them if you decide you need things
    //like listed nodes
    if (memoryPoolLibrary)
    {
	memoryPoolCode.PushStruct = (memory_pool_push_struct*)GetProcAddress(memoryPoolLibrary, "PushStruct");
	memoryPoolCode.PushArray = (memory_pool_push_array*)GetProcAddress(memoryPoolLibrary, "PushArray");
	memoryPoolCode.PoolAlloc = (memory_pool_alloc*)GetProcAddress(memoryPoolLibrary, "PoolAlloc");
	memoryPoolCode.InitArena = (memory_pool_initialize_arena*)GetProcAddress(memoryPoolLibrary, "InitializeArena");
	memoryPoolCode.ClearArena = (memory_pool_clear_arena*)GetProcAddress(memoryPoolLibrary, "ClearArena");
	memoryPoolCode.PushArraySized = (memory_pool_push_array_sized*)GetProcAddress(memoryPoolLibrary, "PushArraySized");
	memoryPoolCode.InitListedMemory = (memory_pool_init_listed_memory*)GetProcAddress(memoryPoolLibrary, "InitializeListedMemory");
	memoryPoolCode.AddListedItem = (memory_pool_add_listed_item*)GetProcAddress(memoryPoolLibrary, "AddListedItem");
	memoryPoolCode.RemoveListedItem = (memory_pool_remove_listed_item*)GetProcAddress(memoryPoolLibrary, "RemoveListedItem");
	memoryPoolCode.AddToEndOfList = (memory_pool_add_to_end*)GetProcAddress(memoryPoolLibrary, "AddToEndOfList");
	memoryPoolCode.RemoveSpecificNode = (memory_pool_remove_specific_node*)GetProcAddress(memoryPoolLibrary, "RemoveSpecificNode");
    }
    else
    {
	MessageBox(NULL, "Memory Framework Library Failed", NULL, MB_ABORTRETRYIGNORE);
    }

    program_memory memory = {};

    memory.transientStorageSize = Megabytes(200);
    memory.permanentStorageSize = Gigabytes(1);

    memoryPoolCode.PoolAlloc(0, MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE, &memory);

    programArenas = (win32_arenas*)memory.permanentStorage;

    size_t initArenaAllocSize = Megabytes(700);
    size_t perFrameArenaAllocSize = Megabytes(100);

    memory.permanentArenaBase = (u8*)memory.permanentStorage + sizeof(win32_arenas);
    memory.transientArenaBase = (u8*)memory.transientStorage + sizeof(win32_arenas);

    memoryPoolCode.InitArena(&programArenas->InitArena, initArenaAllocSize, &memory, e_arena_type::permanent);
    memoryPoolCode.InitArena(&programArenas->perFrameArena, perFrameArenaAllocSize, &memory, e_arena_type::transient);


    
    game_camera gCamera;
    dx_camera dxCam;

#if PACKAGE
    char* win32Path = "../dll/win32_framework.dll";
#else
    char* win32Path = "D:/ExternalCustomAPIs/Win32/dll/win32_framework.dll";
#endif    

    //Win32 Framework Module
    HMODULE win32FrameworkLibrary = LoadLibrary(win32Path);

    if (win32FrameworkLibrary)
    {
	win32Code.Win32ProcessPendingMessages =
	    (win32_process_pending_messages*)GetProcAddress(win32FrameworkLibrary, "Win32ProcessPendingMessages");
	win32Code.Win32LoadGameCode =
	    (win32_load_game_code*)GetProcAddress(win32FrameworkLibrary, "Win32LoadGameCode");
	win32Code.Win32GameCodeSetup =
	    (win32_game_code_setup*)GetProcAddress(win32FrameworkLibrary, "Win32GameCodeSetup");
	win32Code.Win32CheckAndLoadGameCode =
	    (win32_check_and_load_game_code*)GetProcAddress(win32FrameworkLibrary, "CheckAndLoadGameCode");
	win32Code.Win32CreateSpawnableBuffers =
	    (win32_create_spawnable_buffers*)GetProcAddress(win32FrameworkLibrary, "Win32CreateSpawnableBuffers");
	win32Code.Win32FromV4ToXMVECTOR =
	    (win32_from_v4_to_xmvector*)GetProcAddress(win32FrameworkLibrary, "FromV4ToXMVECTOR");
	win32Code.Win32ConvertGameCameraToWin32 =
	    (win32_convert_game_camera_to_win32*)GetProcAddress(win32FrameworkLibrary, "ConvertGameCameraDataToWin32");
	win32Code.Win32FromM4ToXMMATRIX =
	    (win32_from_m4_to_xmmatrix*)GetProcAddress(win32FrameworkLibrary, "FromM4ToXMMATRIX");
	win32Code.Win32ProcessControllerInputs =
	    (win32_process_controller_inputs*)GetProcAddress(win32FrameworkLibrary, "Win32ProcessControllerInputs");
	win32Code.Win32LoadXInput =
	    (win32_load_xinput*)GetProcAddress(win32FrameworkLibrary, "Win32LoadXInput");
	win32Code.Win32ConvertOBJ =
	    (win32_convert_obj*)GetProcAddress(win32FrameworkLibrary, "ConvertGameOBJToDXOBJ"); //ensure this works
	win32Code.Win32CreateTextureBuffers =
	    (win32_create_texture_buffers*)GetProcAddress(win32FrameworkLibrary, "Win32CreateTextureBuffers");
    }
    else
    {
	MessageBox(NULL, "Win32 Framework Library Failed", NULL, MB_ABORTRETRYIGNORE);
    }

#if PACKAGE
    char* parsePath = "../dll/obj_loader.dll";
#else
    char* parsePath = "D:/ExternalCustomAPIs/OBJLoader/dll/obj_loader.dll";
#endif    
    
    HMODULE parseOBJLibrary = LoadLibrary(parsePath);

    
    if (parseOBJLibrary)
    {
	parseObjCode.ParseOBJData = (parse_obj_data*)GetProcAddress(parseOBJLibrary, "ParseOBJData");
    }
    else
    {
	MessageBox(NULL, "Win32 Framework Library Failed", NULL, MB_ABORTRETRYIGNORE);
    }


    game_code_path_cluster gamePaths = 
	win32Code.Win32GameCodeSetup("sail_game_layer.dll",
				     "sail_temp_layer.dll",
				     "sail_lock_layer.tmp",
				     &programState);
    


    //Sail layer code
    win32_game_code sailGameCode =
	win32Code.Win32LoadGameCode(&gamePaths,
				    "SailUpdate",
				    "SailInitialize",
				    &memoryPoolCode,
				    &programArenas->InitArena);
    u32 loadCounter = 120;
    
    sail_update* SailUpdate = (sail_update*)sailGameCode.GameUpdate;
    sail_initialize* SailInitialize = (sail_initialize*)sailGameCode.GameInitialize;

    platform_info platformInfo = {};
    platformInfo.aspect = aspect;
    /*
    memory_arena* setupArena;
    memory_arena* perFrameArena;
    memory_arena* spawnedObjectArena;
      
     */


    platformInfo.frameworkArenas.setupArena = &programArenas->InitArena;
    platformInfo.frameworkArenas.perFrameArena = &programArenas->perFrameArena;

    platformInfo.parseObjCode = &parseObjCode;

    /*
      Init functions
     */
    
    hud gameHUD = {};
    sail_initialize_data sailInitData = {};
    game_camera gameCamera = SailInitialize(&sailInitData, &gameFrameworkCode, &memoryPoolCode, &platformInfo, &memory, &gameHUD);

    //Take the initialzied data here and input it into our Object Assets (when need not all the time plz)
#if ASSET_LOAD
#if LOAD_FROM_FILE

#else    

    WriteEntireObjectAssetFile(&sailInitData.gameObjs, platformInfo.frameworkArenas.perFrameArena);

    //You need to fill in the function above, which means knowing when certain things are initialized, then we run and check for failures and such
#endif    
#endif    
    

    D3D_FEATURE_LEVEL levels[] = {
	D3D_FEATURE_LEVEL_11_1,
	D3D_FEATURE_LEVEL_11_0,
	D3D_FEATURE_LEVEL_10_1,
	D3D_FEATURE_LEVEL_10_0,
	D3D_FEATURE_LEVEL_9_3,
	D3D_FEATURE_LEVEL_9_2,
	D3D_FEATURE_LEVEL_9_1,    
    };

    UINT deviceFlags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
#if !PACKAGE
    deviceFlags|= D3D11_CREATE_DEVICE_DEBUG;
#endif

    D3D_FEATURE_LEVEL featureLevel;

    IDXGIAdapter* adapter = NULL;
    IDXGIFactory6* factory = 0;

    HRESULT hr = {};
    
    hr = CreateDXGIFactory1(__uuidof(IDXGIFactory6), (void**)&factory);
    if (hr != S_OK)
    {
	MessageBox(NULL, "Factory setup failed initialization", NULL, MB_ABORTRETRYIGNORE);	
    }

    //adapter 1 is cpu, adapter 0 is gpu

    factory->EnumAdapters(0, &adapter);

    DXGI_ADAPTER_DESC adDesc = {};
    adapter->GetDesc(&adDesc);
    
    IDXGIOutput* adapterOutput = {};
    hr = adapter->EnumOutputs(1, &adapterOutput);

    HRBox(hr, "Adapter failed xqcl");
    
    hr = D3D11CreateDevice(adapter,
			   D3D_DRIVER_TYPE_UNKNOWN,
			   0,
			   deviceFlags,
			   levels,
			   ArrayCount(levels),
			   D3D11_SDK_VERSION,
			   &d3dDevice,
			   &featureLevel,
			   &context);
    DWORD lastError = GetLastError();
    HRBox(hr, "D3D11 Device Failed", lastError);

    WNDCLASS wc = {};
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = Win32MainWindowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = "Sailing";
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APPICON));
			     


    win32_spawnable_objs win32Buffers = {};        
#if ASSET_LOAD
#if LOAD_FROM_FILE
    
    Assert(OBJECT_COUNT == sailInitData.gameObjs.objFileNum);
    Assert(TEXTURE_COUNT == sailInitData.gameTextures.numOfTextures);
//    Assert(SCREEN_SPACE_TEXTURE_COUNT == 5);
    draw_buffers drawBuffers[OBJECT_COUNT];
    win32Buffers.objDrawnBuffers = drawBuffers;
    win32Buffers.numOf2DTextures = sailInitData.gameTextures.numOfScreenSpaceTextures;

#if PACKAGE
    char* assetFileLocation = "../object.asset";
#else
    char* assetFileLocation = "../package/object.asset";
#endif    
    ReadFromObjectAssetFile(assetFileLocation, &win32Buffers);
    texture_buffers textureBuffers[TEXTURE_COUNT];
    win32Buffers.textureBuffers = textureBuffers;
    i32 screenSpaceLocations[SCREEN_SPACE_TEXTURE_COUNT];
    win32Buffers.screenSpaceLocations = screenSpaceLocations;
    win32Code.Win32CreateTextureBuffers(&sailInitData.gameTextures, d3dDevice, win32Buffers.screenSpaceLocations, win32Buffers.textureBuffers);
#endif        
#else

    win32Code.Win32CreateSpawnableBuffers(&sailInitData.gameObjs,
					  &sailInitData.gameTextures,
					  &win32Buffers,
					  platformInfo.frameworkArenas.setupArena,
					  &programArenas->perFrameArena,
					  &memoryPoolCode,
					  d3dDevice);

#endif    




    global_lighting sun = {};
    v4 sunForward = GetForwardVector(-45.0f, 0.0f);
    sun.lightNormal = win32Code.Win32FromV4ToXMVECTOR(sunForward);

    sun.lightColor = DirectX::XMVectorSet(0.6f, 0.2f, 0.1f, 10.0f);

    

    ocean oceanGrid = {};
    oceanGrid.gameOcean = &sailInitData.gameOcean;
    oceanGrid.win32Grid = CreateGrid(&oceanGrid.gameOcean->planeGrid, platformInfo.frameworkArenas.setupArena);
    ocean_buffers oceanBuffers = CreateOceanBuffers(&oceanGrid);


    //Generating terrain
    win32_grid terrainGrid = CreateGrid(&sailInitData.allTerrain.land[0], platformInfo.frameworkArenas.setupArena);
    grid_buffers terrainBuffers = CreateGridBuffers(&terrainGrid, &sailInitData.allTerrain.land[0]);
    
    if (RegisterClass(&wc))
    {
	RECT rect = {};
	SetRect(&rect, 0, 0, (i32)screenWidth, (i32)screenHeight);

	AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, false);

	i32 windowWidth = rect.right - rect.left;
	i32 windowHeight = rect.bottom - rect.top;

	HWND window = CreateWindow(
	    wc.lpszClassName,
	    "Sailing",
	    WS_OVERLAPPEDWINDOW|WS_VISIBLE,
	    CW_USEDEFAULT, CW_USEDEFAULT,
	    windowWidth, windowHeight,
	    0, 0,
	    hInstance,
	    0);


	if (window)
	{
	    //Get our refresh rate
	    i32 monitorRefreshRate = 60;
	    win32Code.Win32LoadXInput();

#if 1
	    HDC refreshDC = GetDC(window);
	    i32 win32RefreshRate = GetDeviceCaps(refreshDC, VREFRESH);
	    if (win32RefreshRate > 1)
	    {
		monitorRefreshRate = win32RefreshRate;
	    }
#endif

	    r32 gameUpdateHz = (monitorRefreshRate / 2.0f);
	    r32 targetSecondsPerFrame = 1.0f / (r32)monitorRefreshRate;
	    
	    //Creating our swap chain
	    DXGI_SWAP_CHAIN_DESC1 desc = {};
	    desc.BufferCount = 2;
	    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	    desc.SampleDesc.Count = 1;
	    desc.SampleDesc.Quality = 0;
	    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
	    desc.Width = windowWidth;
	    desc.Height = windowHeight;
	    desc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

	    hr = factory->CreateSwapChainForHwnd(
		d3dDevice,
		window,
		&desc,
		0,
		0,
		&swapChain);

	    HRBox(hr, "Swap chain init Failed");	    

	    hr = swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer);
	    HRBox(hr, "Failed to get HR buffer");	    
	    hr = d3dDevice->CreateRenderTargetView(backBuffer, nullptr, &renderTargetView);
	    HRBox(hr, "Render Target Failed");	    

	    backBuffer->GetDesc(&bbDesc);
	    
	    //Post process render target information
	    D3D11_TEXTURE2D_DESC ppDesc = {};
	    ppDesc.Width = (UINT)bbDesc.Width;
	    ppDesc.Height = (UINT)bbDesc.Height;
	    ppDesc.MipLevels = 1;
	    ppDesc.Format = DXGI_FORMAT_R16G16B16A16_UNORM;
	    ppDesc.SampleDesc.Count = 1;
	    ppDesc.SampleDesc.Quality = 0;
	    ppDesc.Usage = D3D11_USAGE_DEFAULT;
	    ppDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
	    ppDesc.CPUAccessFlags = 0;
	    ppDesc.MiscFlags = 0;
	    ppDesc.ArraySize = 1;

	    D3D11_SHADER_RESOURCE_VIEW_DESC ppSrvDesc = {};
	    ppSrvDesc.Format = ppDesc.Format;
	    ppSrvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D; //this may not be right;
	    ppSrvDesc.Texture2D.MostDetailedMip = 0;
	    ppSrvDesc.Texture2D.MipLevels = 1;

	    d3dDevice->CreateTexture2D(&ppDesc, nullptr, &postProcessTexture);
	    hr = d3dDevice->CreateRenderTargetView(postProcessTexture, nullptr, &postProcessRTV);
	    HRBox(hr, "Post Process texture failed");	    	    
	    d3dDevice->CreateShaderResourceView(postProcessTexture, &ppSrvDesc, &postProcessSRV);	    
//3d	    
	    //Ocean texture sample buffers
	    D3D11_SAMPLER_DESC cubemapSampler = {};
	    cubemapSampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	    cubemapSampler.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	    cubemapSampler.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	    cubemapSampler.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	    cubemapSampler.ComparisonFunc = D3D11_COMPARISON_NEVER;
	    cubemapSampler.MinLOD = 0;
	    cubemapSampler.MaxLOD = D3D11_FLOAT32_MAX;

	    hr = d3dDevice->CreateSamplerState(&cubemapSampler, &oceanBuffers.cubemapSamplerState);
	    HRBox(hr, "Cubemap sampler failed");	    	    	    

	    //Get the texture desc from initialized texture
	    D3D11_TEXTURE2D_DESC tex2DCubeMap;	    

	    win32Buffers.textureBuffers[tl_skybox - 1].textureData->GetDesc(&tex2DCubeMap);


	    thread_context dummy;
	    char* nxn = "../data/textures/skybox/nx.bmp";
	    char* nyn = "../data/textures/skybox/ny.bmp";
	    char* nzn = "../data/textures/skybox/nz.bmp";
	    char* pxn = "../data/textures/skybox/px.bmp";
	    char* pyn = "../data/textures/skybox/py.bmp";
	    char* pzn = "../data/textures/skybox/pz.bmp";   
	    char* allNames[6] = {pxn, nxn, pyn, nyn, pzn, nzn};
	    

	    //may be dead code
	    loaded_bitmap testBMP = DEBUGLoadBMP(&dummy,
					    DEBUGPlatformReadEntireFile,
					    pzn,
					    &memoryPoolCode,
					    platformInfo.frameworkArenas.perFrameArena);	    
	    
	    
	    D3D11_TEXTURE2D_DESC skyboxCubemapDesc = {};
	    skyboxCubemapDesc.Width = testBMP.width;
	    skyboxCubemapDesc.Height = testBMP.height;
	    skyboxCubemapDesc.MipLevels = 1;
	    skyboxCubemapDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	    skyboxCubemapDesc.SampleDesc.Count = 1;
	    skyboxCubemapDesc.SampleDesc.Quality = 0;
	    skyboxCubemapDesc.Usage = D3D11_USAGE_DEFAULT;
	    skyboxCubemapDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	    skyboxCubemapDesc.CPUAccessFlags = 0;
	    skyboxCubemapDesc.ArraySize = 6;
	    skyboxCubemapDesc.MiscFlags = D3D11_RESOURCE_MISC_TEXTURECUBE;

	    D3D11_SUBRESOURCE_DATA skyboxData[6];



	    
	    for (i32 i = 0; i < 6; i++)
	    {
		char* name = allNames[i];
		loaded_bitmap bitmap = DEBUGLoadBMP(&dummy,
						    DEBUGPlatformReadEntireFile,
						    name,
						    &memoryPoolCode,
						    platformInfo.frameworkArenas.perFrameArena);
		UINT faceSizeInBytes = bitmap.width * bitmap.height * sizeof(u32);
		skyboxData[i].pSysMem = bitmap.pixels;
		skyboxData[i].SysMemPitch = bitmap.width * sizeof(u32);
		skyboxData[i].SysMemSlicePitch = 0;
	    }




	    hr = d3dDevice->CreateTexture2D(&skyboxCubemapDesc, skyboxData, &oceanBuffers.skyboxBuffer);
	    HRBox(hr, "Skybox texture failed");	    	    	    	    
	    

	    D3D11_SHADER_RESOURCE_VIEW_DESC cubeMapSRV;
	    cubeMapSRV.Format = skyboxCubemapDesc.Format;
	    cubeMapSRV.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
	    cubeMapSRV.TextureCube.MostDetailedMip = 0;
	    cubeMapSRV.TextureCube.MipLevels = 1;

	    hr = d3dDevice->CreateShaderResourceView(oceanBuffers.skyboxBuffer,
						     &cubeMapSRV,
						     &oceanBuffers.cubeMapSRV);
	    HRBox(hr, "Ocean  buffer failed init");	    	    	    	    	    


	    sail_constant_buffers sailConstantBuffers = {};

	    //terrain texture height map testing
	    D3D11_SAMPLER_DESC terrainSamplerDesc = {};
	    terrainSamplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	    terrainSamplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	    terrainSamplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	    terrainSamplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	    terrainSamplerDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
	    terrainSamplerDesc.MinLOD = 0;
	    terrainSamplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

	    hr = d3dDevice->CreateSamplerState(&terrainSamplerDesc, &terrainSamplerState);


	    loaded_bitmap terrainBitmap = DEBUGLoadBMP(&dummy,
						       DEBUGPlatformReadEntireFile,
						       "../data/textures/terrain_height.bmp",
						       &memoryPoolCode,
						       platformInfo.frameworkArenas.perFrameArena);

	    
	    D3D11_TEXTURE2D_DESC terrainTextureDesc = {};
	    terrainTextureDesc.Width = terrainBitmap.width;
	    terrainTextureDesc.Height = terrainBitmap.height;
	    terrainTextureDesc.MipLevels = 1;
	    terrainTextureDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	    terrainTextureDesc.SampleDesc.Count = 1;
	    terrainTextureDesc.SampleDesc.Quality = 0;
	    terrainTextureDesc.Usage = D3D11_USAGE_DEFAULT;
	    terrainTextureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	    terrainTextureDesc.CPUAccessFlags = 0;
	    terrainTextureDesc.MiscFlags = 0;
	    terrainTextureDesc.ArraySize = 1;

	    D3D11_SUBRESOURCE_DATA terrainTextureData = {};
	    terrainTextureData.pSysMem = terrainBitmap.pixels;
	    terrainTextureData.SysMemPitch = terrainBitmap.width * sizeof(u32);

	    D3D11_SHADER_RESOURCE_VIEW_DESC terrainSRVDesc;
	    terrainSRVDesc.Format = terrainTextureDesc.Format;
	    terrainSRVDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	    terrainSRVDesc.Texture2D.MostDetailedMip = 0;
	    terrainSRVDesc.Texture2D.MipLevels = 1;
	    
	    
	    hr = d3dDevice->CreateTexture2D(&terrainTextureDesc, &terrainTextureData, &terrainTexture);
	    hr = d3dDevice->CreateShaderResourceView(terrainTexture, &terrainSRVDesc, &terrainSRV);
	    
	    D3D11_DEPTH_STENCIL_DESC depthDesc3D = {};
	    depthDesc3D.DepthEnable = TRUE;
	    depthDesc3D.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
	    depthDesc3D.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;



	    hr = d3dDevice->CreateDepthStencilState(&depthDesc3D, &default3DDepthState);
	    HRBox(hr, "Depth 3D stencil failed init");	    
	    
	    D3D11_TEXTURE2D_DESC depthStencilDesc = {};
	    depthStencilDesc.Width = (UINT)bbDesc.Width;
	    depthStencilDesc.Height = (UINT)bbDesc.Height;
	    depthStencilDesc.MipLevels = 1;
	    depthStencilDesc.ArraySize = 1;
	    depthStencilDesc.Format = DXGI_FORMAT_R24G8_TYPELESS;
	    depthStencilDesc.SampleDesc.Count = 1;
	    depthStencilDesc.Usage = D3D11_USAGE_DEFAULT;
	    depthStencilDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
	    
	    hr = d3dDevice->CreateTexture2D(&depthStencilDesc,
					    nullptr,
					    &depthStencil);
	    HRBox(hr, "Depth 2D stencil failed init"); 

	    D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc = {};
	    dsvDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	    dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;

	    hr = d3dDevice->CreateDepthStencilView(depthStencil,
						   &dsvDesc,
						   &depthStencilView);
	    HRBox(hr, "Depth 2D stencil view failed init"); 	    

	    D3D11_SHADER_RESOURCE_VIEW_DESC stencilSRVDesc = {};
	    stencilSRVDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
	    stencilSRVDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	    stencilSRVDesc.Texture2D.MipLevels = 1;
	    hr = d3dDevice->CreateShaderResourceView(depthStencil, &stencilSRVDesc, &ppDepthSRV);
	    HRBox(hr, "Depth PP 2D stencil view failed init"); 	    	    


	    D3D11_SAMPLER_DESC ppSampDesc = {};
	    ppSampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	    ppSampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
	    ppSampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
	    ppSampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
	    ppSampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
	    ppSampDesc.MinLOD = 0;
	    ppSampDesc.MaxLOD = D3D11_FLOAT32_MAX;

	    d3dDevice->CreateSamplerState(&ppSampDesc, &postProcessSamplerState);



//2d

	    D3D11_DEPTH_STENCIL_DESC depthDesc2D = {};
	    depthDesc2D.DepthEnable = FALSE;
	    depthDesc2D.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;

	    hr = d3dDevice->CreateDepthStencilState(&depthDesc2D, &disableDepthState);
	    HRBox(hr, "Disable depth stencil init failed"); 	    	    	    

	    D3D11_BLEND_DESC blendDesc = {};
	    blendDesc.RenderTarget[0].BlendEnable = TRUE;
	    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
	    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
	    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
	    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
	    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
	    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;


	    hr = d3dDevice->CreateBlendState(&blendDesc, &alphaBlendState);
	    HRBox(hr, "Blend state failed init"); 	    	    	    	    

	    

	    viewport.Height = (r32)bbDesc.Height;
	    viewport.Width = (r32)bbDesc.Width;
	    viewport.MinDepth = 0;
	    viewport.MaxDepth = 1;

	    context->RSSetViewports(1, &viewport);

	    shaders gameShaders = {};
	    
	    CreateShaders(&gameShaders);

	    game_input input[2] = {};
	    game_input* newInput = &input[0];
	    game_input* oldInput = &input[1];
	    
	    programState.running = true;

	    LARGE_INTEGER frequency = {};
	    QueryPerformanceFrequency(&frequency);
	    perfCountFrequency = frequency.QuadPart;
	    
	    LARGE_INTEGER startTime;
	    LARGE_INTEGER endTime;

	    LARGE_INTEGER lastCounter;
	    QueryPerformanceCounter(&lastCounter);
	    


	    //Init our dynamic constant buffer
	    //This can be moved outside to a new function when
	    //need/when I create more buffers for the game, but rn it's just here
	    D3D11_BUFFER_DESC cbDesc = {};
	    cbDesc.Usage = D3D11_USAGE_DYNAMIC;
	    cbDesc.ByteWidth = sizeof(object_constants);
	    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	    

	    
	    hr = d3dDevice->CreateBuffer(&cbDesc, NULL, &sailConstantBuffers.dynamicVBuffer);
	    HRBox(hr, "Dynamic vbuffer failed init"); 	    	    	    	    	    

	    D3D11_BUFFER_DESC lightDesc = {};
	    lightDesc.Usage = D3D11_USAGE_DEFAULT;
	    lightDesc.ByteWidth = sizeof(global_lighting);//change this struct
	    lightDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	    lightDesc.CPUAccessFlags = 0;

	    D3D11_SUBRESOURCE_DATA sunData;
	    ZeroMemory(&sunData, sizeof(D3D11_SUBRESOURCE_DATA));
	    sunData.pSysMem = &sun;
	    sunData.SysMemPitch = 0;
	    sunData.SysMemSlicePitch = 0;

	    hr = d3dDevice->CreateBuffer(&lightDesc, &sunData, &sailConstantBuffers.sunBuffer);
	    HRBox(hr, "There is no sun"); 	    	    	    	    	    	    
	    
	    D3D11_BUFFER_DESC pCbDesc = {};
	    pCbDesc.Usage = D3D11_USAGE_DYNAMIC;
	    pCbDesc.ByteWidth = sizeof(material_constants);
	    pCbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	    pCbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	    hr = d3dDevice->CreateBuffer(&pCbDesc, NULL, &sailConstantBuffers.dynamicPBuffer);
	    HRBox(hr, "Material buffers failed"); 	    	    	    	    	    	    	    

	    D3D11_BUFFER_DESC odDesc = {};
	    odDesc.Usage = D3D11_USAGE_DYNAMIC;
	    odDesc.ByteWidth = sizeof(ocean_update);
	    odDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	    odDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;


	    CreateLineSegmentConstantBuffers(&sailConstantBuffers);
	    
	    //Creating the sampler states for textures

	    u16 uiQuadIndices[] = {0, 1, 2, 2, 1, 3};
	    
	    CD3D11_BUFFER_DESC uiIndexDesc(
		sizeof(u16) * 6,
		D3D11_BIND_INDEX_BUFFER);

	    D3D11_SUBRESOURCE_DATA uiIndexData;
	    ZeroMemory(&uiIndexData, sizeof(D3D11_SUBRESOURCE_DATA));
	    uiIndexData.pSysMem = uiQuadIndices;
	    uiIndexData.SysMemPitch = 0;
	    uiIndexData.SysMemSlicePitch = 0;

 
	    hr = d3dDevice->CreateBuffer(&uiIndexDesc, &uiIndexData, &uiIndexBuffer);
	    HRBox(hr, "UI index buffer failed");

	    //Create dummy uiVertexBuffer
	    CD3D11_BUFFER_DESC uiVertDesc(
		sizeof(ui_vertex) * 4,
		D3D11_BIND_VERTEX_BUFFER);
	    D3D11_SUBRESOURCE_DATA uiVertexData;
	    ZeroMemory(&uiVertexData, sizeof(D3D11_SUBRESOURCE_DATA));

	    ui_vertex tempVerts[] =
	    {
		{-1.0f, -1.0f},
		{-1.0f, 1.0f},
		{1.0f, -1.0f},
		{1.0f, 1.0f}
	    };
	    
	    uiVertexData.pSysMem = &tempVerts;
	    uiVertexData.SysMemPitch = 0;
	    uiVertexData.SysMemSlicePitch = 0;

	    hr = d3dDevice->CreateBuffer(&uiVertDesc, &uiVertexData, &uiVertexBuffer);
	    HRBox(hr, "UI vertex buffer failed");
	    
	    

	    D3D11_BUFFER_DESC fogDesc = {};
	    fogDesc.Usage = D3D11_USAGE_DEFAULT;
	    fogDesc.ByteWidth = sizeof(fog_constants);
	    fogDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	    fogDesc.CPUAccessFlags = 0;

	    fog_constants fog = {};
	    fog.fogColor = DirectX::XMVectorSet(0.5f, 0.6f, 0.7f, 0.5f);
	    fog.fogStart = 0.0f;
	    fog.fogEnd = 100.0f;
	    fog.nearZ = gameCamera.nearZ;
	    fog.farZ = gameCamera.farZ;
	    fog.fogHeightFalloff = 0.05f;
	    fog.fogBaseHeight = 1.0f;
	    fog.baseFogDensity = 0.008f;

	    D3D11_SUBRESOURCE_DATA fogData;
	    ZeroMemory(&fogData, sizeof(D3D11_SUBRESOURCE_DATA));
	    fogData.pSysMem = &fog;
	    fogData.SysMemPitch = 0;
	    fogData.SysMemSlicePitch = 0;

	    hr = d3dDevice->CreateBuffer(&fogDesc, &fogData, &sailConstantBuffers.fogBuffer);
	    HRBox(hr, "Fog failed");	    
	    
	    D3D11_BUFFER_DESC transformsDesc = {};
	    transformsDesc.Usage = D3D11_USAGE_DEFAULT;
	    transformsDesc.ByteWidth = sizeof(post_process_transforms_constants);
	    transformsDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	    transformsDesc.CPUAccessFlags = 0;

	    post_process_transforms_constants ppTransforms = {};
	    ppTransforms.invViewProj = win32Code.Win32FromM4ToXMMATRIX(gameCamera.viewInv);
	    ppTransforms.cameraWorldPos = win32Code.Win32FromV4ToXMVECTOR(gameCamera.position);
	    ppTransforms.sunDir = sun.lightNormal;
	    
	    D3D11_SUBRESOURCE_DATA transformsData;
	    ZeroMemory(&transformsData, sizeof(D3D11_SUBRESOURCE_DATA));
	    transformsData.pSysMem = &ppTransforms;
	    transformsData.SysMemPitch = 0;
	    transformsData.SysMemSlicePitch = 0;

	    hr = d3dDevice->CreateBuffer(&transformsDesc, &transformsData, &sailConstantBuffers.fogTransformsBuffer);
	    HRBox(hr, "Fog transform failed");
	    
	    D3D11_SAMPLER_DESC samplerDesc = {};
	    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;

	    samplerDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
	    samplerDesc.MinLOD = 0;
	    samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

	    
	    hr = d3dDevice->CreateSamplerState(&samplerDesc, &textureSamplerState);
	    HRBox(hr, "Sampler state for textures failed");	    

	    D3D11_SAMPLER_DESC uiSamplerDesc = {};
	    uiSamplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	    uiSamplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
	    uiSamplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
	    uiSamplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;

	    hr = d3dDevice->CreateSamplerState(&uiSamplerDesc, &uiTextureSamplerState);
	    HRBox(hr, "Sampler state for UI failed");	    	    


	    
	    RAWINPUTDEVICE rid[1];
	    rid[0].usUsagePage = 0x01;
	    rid[0].usUsage = 0x02;
	    rid[0].dwFlags = RIDEV_NOLEGACY;
	    rid[0].hwndTarget = window;

	    game_state gameState = {};
	    gameState.gameHUD = &gameHUD;
	    gameState.gameOcean = &sailInitData.gameOcean;
	    gameState.terrainInfo = &sailInitData.allTerrain;
	    gameState.player = &sailInitData.player;
	    for (i32 i = 0; i < HEALTHBARCOUNT; i++)
	    {
		gameState.allHealthBars[i] = sailInitData.allHealthBars[i];
	    }

	    
	    boat_entity* boat = &sailInitData.boat;
	    boat->oceanGridLocation = {0.0f, BOATFROMWATER, 0.0f, 0.0f};
	    
	    if (RegisterRawInputDevices(rid, 1, sizeof(rid[0])) == FALSE)
	    {
		OutputDebugString("Input device NOT registered\n");
	    }
	    while (programState.running)
	    {
		QueryPerformanceCounter(&startTime);
		
		loadCounter = win32Code.Win32CheckAndLoadGameCode(&gamePaths,
								  &sailGameCode,
								  &memoryPoolCode,
								  &programArenas->InitArena);

		game_controller_input* oldKeyboardController = GetController(oldInput, 0);
		game_controller_input* newKeyboardController = GetController(newInput, 0);
		
		newKeyboardController->isConnected = true;
		for (i32 buttonIndex = 0; buttonIndex < ArrayCount(newKeyboardController->buttons); ++buttonIndex)
		{
		    newKeyboardController->buttons[buttonIndex].endedDown =
			oldKeyboardController->buttons[buttonIndex].endedDown;
		}
		mouse_movements mouse = {};
		
		win32Code.Win32ProcessPendingMessages(newKeyboardController,
						      oldKeyboardController,
						      newInput, oldInput,
						      &mouse,
						      &memoryPoolCode,
						      &programArenas->perFrameArena,
						      &programState);


		win32Code.Win32ProcessControllerInputs(newInput, oldInput);
		
		gameCamera.xChange = deltaTime * (0.3f * mouse.loc.x);
		gameCamera.yChange = deltaTime * (0.3f * mouse.loc.y);


		//The rest of the stuff (besides rendering) we see in win32_dx11.cpp should all be moved to our
		//game code bc it's something we want to separate from the platform, and since
		//I spent the time creating a separate math library, I would actually like to use it
		SailUpdate(&gameFrameworkCode, &memoryPoolCode, newInput, &gameCamera, deltaTime, &sailInitData, &gameState);



		sail_type* main = &boat->sailInfo.mainSail;
		

		v4 oceanNewLoc = {boat->objInfo->modelTransform.location.x, BOATFROMWATER, boat->objInfo->modelTransform.location.z, 1.0f};
		v4 oceanScale = {1.0f, 1.0f, 1.0f, 1.0f};
		v4 oceanRotation = QuaternionIdentity();
		oceanGrid.gameOcean->planeGrid.modelMat = CreateModelMatrix(oceanScale,
							oceanRotation,
							oceanNewLoc);

#if 1
		char normalBoat[256];
		sprintf_s(normalBoat, sizeof(normalBoat), "Time Spent Winching: %f\n",
			  boat->rOutput);
		OutputDebugString(normalBoat); 
#endif
				
		



		game_camera_data gCamData = {};
		gCamData.world = gameCamera.world;
		gCamData.view = gameCamera.view;
		gCamData.projection = gameCamera.projection;
		gCamData.position = gameCamera.position;
		gCamData.invView = gameCamera.viewInv;
		
		win32Code.Win32ConvertGameCameraToWin32(&dxCam, &gCamData);



		Render(&sailInitData.gameObjs, &win32Buffers, &sailConstantBuffers, &gameShaders, &dxCam, &oceanBuffers, &oceanGrid, &sun, &gameState, &terrainGrid, &terrainBuffers);

		swapChain->Present(1, 0);

		LARGE_INTEGER workCounter = {};
		QueryPerformanceCounter(&workCounter);
		r32 workSecondsElapsed = Sail32GetSecondsElapsed(lastCounter, workCounter);
		r32 secondsElapsedForFrame = workSecondsElapsed;

		if (secondsElapsedForFrame < targetSecondsPerFrame)
		{
		    DWORD sleepMs = 0;
		    while (secondsElapsedForFrame < targetSecondsPerFrame)
		    {
			if (sleepIsGranular)
			{
			    sleepMs = (DWORD)(1000.0f * (targetSecondsPerFrame - secondsElapsedForFrame));
			    if (sleepMs > 0)
			    {
				Sleep(sleepMs - 1);
			    }
			}
			secondsElapsedForFrame = Sail32GetSecondsElapsed(lastCounter,
									 Sail32GetWallClock());
			
		    }
		    r32 testSecondsForFrame = Sail32GetSecondsElapsed(lastCounter, Sail32GetWallClock());
		    if (testSecondsForFrame < targetSecondsPerFrame)
		    {
			//Frame was missed error
		    }
		}
		else
		{
		    //also missed a frame
		}


		

		//after spin
		LARGE_INTEGER endCounter = Sail32GetWallClock();

		gameState.msPerFrame = (1000.0f * Sail32GetSecondsElapsed(lastCounter,
									  Sail32GetWallClock()));

		lastCounter = endCounter;
		game_input* temp = newInput;
		newInput = oldInput;
		oldInput = temp;

		memoryPoolCode.ClearArena(&programArenas->perFrameArena);

		QueryPerformanceCounter(&endTime);
		LONGLONG elapsed = endTime.QuadPart - startTime.QuadPart;
		deltaTime = (r32)((r32)elapsed / (r32)frequency.QuadPart);

		r32 elapsedR = (r32)elapsed;
		char timeBuffer[256];
		sprintf_s(timeBuffer, sizeof(timeBuffer), "%i : %i\n",
			  gameState.worldClock.gameCurrentTime.hour,
			  gameState.worldClock.gameCurrentTime.minutes);

		OutputDebugString(timeBuffer);

	    }
	}
    }
	
    return(0);
}
