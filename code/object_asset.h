#if !defined(OBJECT_ASSET_H)

struct object_asset_header
{
    i32 numOfPackets;
    object_asset_packet* packet;
};

struct packet_info
{
    i32 indexSize;
    i32 vertexSize;
};

struct packet_data
{
    i32* indices;
    i32* vertices;
};

struct object_asset_packet
{
    packet_info packetInfo;
    packet_data packetData;
};


#define OBJECT_ASSET_H
#endif
