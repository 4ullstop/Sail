#if !defined(OBJECT_ASSET_H)

struct object_asset_header
{
    i32 numOfPackets;
};

struct packet_info
{
    i32 indexCount;
    i32 vertPosColorCount;
    i32 faceCount;
    i32 numOfMaterials;
    size_t packetDataSize;
};

#define OBJECT_ASSET_H
#endif
