 #include "object_asset.h"

/*
  In our main program,
   - Divert the rest of the game based on a compiler flag
   - Use what has been loaded and divert to this file which writes to an external file
   - Based on another compiler flag, if we want to load from our asset file, rather than
   the current loading from memory, we load from this file using the Read function to read it from
   a physical file
 */


internal size_t
PackOBJData(obj* currObj, HANDLE fileHandle, memory_arena* tempArena)
{
    //pull from win32code
    BOOL success = 0;
    DWORD bytesWritten = 0;
    obj_conversion conversion = win32Code.Win32ConvertOBJ(currObj, tempArena, &memoryPoolCode);
    packet_info packetInfo = {};
    packetInfo.indexCount = conversion.indexCount;
    packetInfo.vertPosColorCount = conversion.vertCount;
    packetInfo.faceCount = conversion.faceCount;
    packetInfo.numOfMaterials = conversion.numOfMaterials;
    size_t float3Size = sizeof(DirectX::XMFLOAT3);
    size_t float2Size = sizeof(DirectX::XMFLOAT2);
    size_t vertColPosSize = (float3Size + float3Size + float2Size) * packetInfo.vertPosColorCount;
    size_t indexSize = sizeof(u16) * packetInfo.indexCount;
    size_t materialIndexSize = sizeof(u32) * packetInfo.faceCount;
    size_t float4Size = sizeof(DirectX::XMFLOAT4);
    size_t materialSize = (float4Size + float4Size + float4Size + float4Size) * packetInfo.numOfMaterials;
    size_t totalBytesWritten = 0;
    
    packetInfo.packetDataSize = vertColPosSize + indexSize + sizeof(packetInfo) + materialIndexSize + materialSize;
    
    success = WriteFile(fileHandle,
			&packetInfo,
			sizeof(packetInfo),
			&bytesWritten,
			0);
    totalBytesWritten += bytesWritten;
    
    Assert((success) && (bytesWritten > 0));    

    for (i32 i = 0; i < packetInfo.vertPosColorCount; i++)
    {
	success = WriteFile(fileHandle,
			    &conversion.objVerts[i].pos,
			    sizeof(conversion.objVerts[i].pos),
			    &bytesWritten,
			    0);
	Assert((success) && (bytesWritten > 0));
	totalBytesWritten += bytesWritten;
	
	success = WriteFile(fileHandle,
			    &conversion.objVerts[i].color,
			    sizeof(conversion.objVerts[i].color),
			    &bytesWritten,
			    0);

	Assert((success) && (bytesWritten > 0));
	totalBytesWritten += bytesWritten;	

	success = WriteFile(fileHandle,
			    &conversion.objVerts[i].texCoord,
			    sizeof(conversion.objVerts[i].texCoord),
			    &bytesWritten,
			    0);
	Assert((success) && (bytesWritten > 0));
	totalBytesWritten += bytesWritten;	
    }


    for (i32 i = 0; i < packetInfo.indexCount; i++)
    {
	u16 index  = conversion.indices[i];

	success = WriteFile(fileHandle,
			    &index,
			    sizeof(index),
			    &bytesWritten,
			    0);
	Assert((success) && (bytesWritten > 0));
	totalBytesWritten += bytesWritten;	
    }

    if (conversion.hasMaterials)
    {
	for (i32 i = 0; i < packetInfo.faceCount; i++)
	{
	    u32 matIndex = conversion.materialIndices[i];
	    success = WriteFile(fileHandle,
				&matIndex,
				sizeof(matIndex),
				&bytesWritten,
				0);
	    Assert((success) && (bytesWritten > 0));
	    totalBytesWritten += bytesWritten;
	}

	for (i32 i = 0; i < packetInfo.numOfMaterials; i++)
	{

	    success = WriteFile(fileHandle,
				&conversion.materialProperties[i].matColor,
				sizeof(conversion.materialProperties[i].matColor),
				&bytesWritten,
				0);
	    Assert((success) && (bytesWritten > 0));
	    totalBytesWritten += bytesWritten;	    
	    
	    success = WriteFile(fileHandle,
				&conversion.materialProperties[i].specular,
				sizeof(conversion.materialProperties[i].specular),
				&bytesWritten,
				0);
	    Assert((success) && (bytesWritten > 0));
	    totalBytesWritten += bytesWritten;	    
	    
	    success = WriteFile(fileHandle,
				&conversion.materialProperties[i].ambient,
				sizeof(conversion.materialProperties[i].ambient),
				&bytesWritten,
				0);
	    Assert((success) && (bytesWritten > 0));
	    totalBytesWritten += bytesWritten;	    
	    
	    success = WriteFile(fileHandle,
				&conversion.materialProperties[i].emmisive,
				sizeof(conversion.materialProperties[i].emmisive),
				&bytesWritten,
				0);
	    Assert((success) && (bytesWritten > 0));
	    totalBytesWritten += bytesWritten;	    

	}
	
    }
    return(totalBytesWritten);
}

//write to data portion of packet, then write all the info

internal void
WriteEntireObjectAssetFile(game_loaded_objs* gameObjs, memory_arena* tempArena)
{

    thread_context dummyThread = {};
//    DEBUGPlatformWriteEntireFile(&dummyThread, "../package/object.asset", sizeof(), (void*)objects);
    /*
      Write to our header,
      Loop through our objects and write them into our packets using WriteSinglePacket
     */

    char* filename = "../package/object.asset";
    HANDLE fileHandle = CreateFile(filename,
				   GENERIC_WRITE,
				   0,
				   0,
				   OPEN_ALWAYS,
				   0,
				   0);

    if (fileHandle != INVALID_HANDLE_VALUE)
    {
	object_asset_header fileHeader = {};
	fileHeader.numOfPackets = gameObjs->objFileNum;

	BOOL success = 0;
	DWORD bytesWritten = 0;
	success = WriteFile(fileHandle, &fileHeader, sizeof(fileHeader), &bytesWritten, 0);
	Assert((success) && (bytesWritten > 0));    
	
	obj* objsToPack = gameObjs->staticLoadedObjs;
	for (i32 i = 0; i < fileHeader.numOfPackets; i++)
	{
	    Assert(objsToPack);
	    size_t written = PackOBJData(objsToPack, fileHandle, tempArena);
	    objsToPack++;
	}

	CloseHandle(fileHandle);
    }
}

internal draw_buffers
ReadPacket(void* fileView)
{
    //fileView -= fileHeader
    u8* fileBase = (u8*)fileView;
    draw_buffers result = {};
    packet_info* currentInfo = (packet_info*)fileView;
    
    i32 indexCount = currentInfo->indexCount;
    i32 vertPosColCount = currentInfo->vertPosColorCount;
    i32 materialIndexCount = currentInfo->faceCount;
    i32 materialCount = currentInfo->numOfMaterials;

    result.indexCount = indexCount;
    result.faceCount = materialIndexCount;
    result.hasMaterials = (materialIndexCount > 0) ? 1 : 0;
    size_t vertPosColSize = vertPosColCount * sizeof(vertex_position_color);
    size_t indexSize = indexCount * sizeof(u16);
    size_t materialIndexSize = materialIndexCount * sizeof(u32);
    size_t materialSize = materialCount * sizeof(material_properties);    

    size_t currentPacketSize = vertPosColSize + indexSize + materialIndexSize + materialSize + sizeof(packet_info);


    void* fileIndex = fileBase + sizeof(packet_info);
    fileBase = (u8*)fileIndex;

    HRESULT hr = {};
    
    D3D11_BUFFER_DESC vertexDesc;
    vertexDesc.Usage = D3D11_USAGE_DEFAULT;
    vertexDesc.ByteWidth = (UINT)vertPosColSize;
    vertexDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vertexDesc.CPUAccessFlags = 0;
    vertexDesc.MiscFlags = 0;

    D3D11_SUBRESOURCE_DATA vertexData;
    ZeroMemory(&vertexData, sizeof(D3D11_SUBRESOURCE_DATA));
    vertexData.pSysMem = (vertex_position_color*)fileIndex;

    hr = d3dDevice->CreateBuffer(&vertexDesc,
				 &vertexData,
				 &result.vertexBuffer);
    Assert(!hr);

    fileIndex = fileBase + vertPosColSize;
    fileBase = (u8*)fileIndex;


    CD3D11_BUFFER_DESC indexDesc(
	(UINT)indexSize,
	D3D11_BIND_INDEX_BUFFER);
    
    D3D11_SUBRESOURCE_DATA indexData;
    ZeroMemory(&indexData, sizeof(D3D11_SUBRESOURCE_DATA));
    indexData.pSysMem = (u16*)fileIndex;
    indexData.SysMemPitch = 0;
    indexData.SysMemSlicePitch = 0;

    hr = d3dDevice->CreateBuffer(&indexDesc,
				 &indexData,
				 &result.indexBuffer);
    Assert(!hr);
    if (currentInfo->numOfMaterials > 0)
    {
	fileIndex = fileBase + indexSize;
	fileBase = (u8*)fileIndex;

	
	D3D11_BUFFER_DESC matDesc = {};
	matDesc.Usage = D3D11_USAGE_IMMUTABLE;
	matDesc.ByteWidth = (UINT)materialIndexSize;
	matDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	matDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	matDesc.StructureByteStride = sizeof(u32);

	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem = (u32*)fileIndex;

	fileIndex = fileBase + materialIndexSize;
	fileBase = (u8*)fileIndex;


	hr = d3dDevice->CreateBuffer(&matDesc, &initData, &result.materialBuffer);
	Assert(!hr);	
	hr = d3dDevice->CreateShaderResourceView(result.materialBuffer, nullptr, &result.materialResourceView);
	Assert(!hr);	

	D3D11_BUFFER_DESC matAtDesc = {};
	matAtDesc.Usage = D3D11_USAGE_DEFAULT;
	matAtDesc.ByteWidth = (UINT)materialSize;
	matAtDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	matAtDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	matAtDesc.StructureByteStride = sizeof(material_properties);

	D3D11_SUBRESOURCE_DATA matInitData = {};
	matInitData.pSysMem = (material_properties*)fileIndex;

	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
	srvDesc.Buffer.FirstElement = 0;
	srvDesc.Buffer.NumElements = materialCount;

	hr = d3dDevice->CreateBuffer(&matAtDesc, &matInitData, &result.materialPropertiesBuffer);
	Assert(!hr);	
	hr = d3dDevice->CreateShaderResourceView(result.materialPropertiesBuffer,
						 &srvDesc,
						 &result.materialPropertiesView);
	Assert(!hr);	
    }
    result.bufferInc = currentPacketSize;
    return(result);
}

internal void
ReadFromObjectAssetFile(char* filename, win32_spawnable_objs* win32Objs)
{

    HANDLE filehandle = CreateFile(filename,
				   GENERIC_READ,
				   0,
				   0,
				   OPEN_EXISTING,
				   0,
				   0);
    DWORD fileSize = 0;
    fileSize = GetFileSize(filehandle, NULL);

    HANDLE mappedHandle = CreateFileMapping(filehandle,
					    NULL,
					    PAGE_READONLY,
					    0,
					    fileSize,
					    0);
    
    if (filehandle != INVALID_HANDLE_VALUE)
    {
	DWORD lastError;
	LPVOID fileView = MapViewOfFile(mappedHandle,
					FILE_MAP_READ,
					0, 0, fileSize);
	lastError = GetLastError();
	
	object_asset_header* header = (object_asset_header*)fileView;
	i32 packetNum = header->numOfPackets;

	//advance by header size
	u8* fileBase = (u8*)fileView;
	void* fileIndex = fileBase + sizeof(object_asset_header);
	
	fileBase = (u8*)fileIndex;

	//currently this is using dynamic allocation, make this static when you know how many objects you'll
	//have in your game!!

	draw_buffers* win32DrawnBuffers = win32Objs->objDrawnBuffers;
	Assert(win32DrawnBuffers);


	for (i32 i = 0; i < packetNum; i++)
	{
	    Assert(win32DrawnBuffers);

	    draw_buffers newBuffer = ReadPacket(fileIndex);
	    *(win32DrawnBuffers) = newBuffer;
	    win32DrawnBuffers++;

	    fileIndex = fileBase + newBuffer.bufferInc;
	    fileBase = (u8*)fileIndex;


	}
    }
}
