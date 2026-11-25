#include "object_asset.h"


internal void
WriteToObjectAssetFile(object_asset_packet* newPacket)
{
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
	//write the start of the packet
	DWORD bytesWritten = 0;
	BOOL success = 0;
	success = WriteFile(fileHandle,
			    &packetInfo,
			    sizeof(packetInfo),
			    &bytesWritten,
			    0
	    );

	Assert((success) && (bytesWritten > 0);	    	

	for (i32 i = 0; i < newPacket->packetInfo.indexSize; i++)
	{
	    success = WriteFile(fileHandle,
				newPacket->packetData.indices[i],
				sizeof(newPacket->packetData.indices[i])
				&bytesWritten, 0);
	    Assert((success) && (bytesWritten > 0);

	    //do error checking n stuff
	}

	for (i32 i = 0; i < newPacket->packetInfo.vertexSize; i++)
	{
	    success = WriteFile(fileHandle,
				newPacket->packetData.vertices[i],
				sizeof(newPacket->packetData.vertices[i]),
				&bytesWritten, 0);
	    Assert((success) && (bytesWritten > 0);	    

	    
	}
    }
    
}

internal void
WriteEntireObjectAssetFile()
{

    thread_context dummyThread = {};
    DEBUGPlatformWriteEntireFile(&dummyThread, "../package/object.asset", sizeof(), (void*)objects);
}

internal void
ReadFromObjectAssetFile()
{

    HANDLE filehandle = CreateFile(filename,
				   GENERIC_READ,
				   0,
				   0,
				   OPEN_EXISTING,
				   0,
				   0);
    if (filehandle != INVALID_HANDLE_VALUE)
    {
	MapViewOfFile(filehandle,
		      FILE_MAP_READ,
		      0, 0);
		      

    }
}
