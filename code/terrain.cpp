#include "terrain.h"

internal grid
InitTerrainGrid(v4 location, v2 dimensions, v2U sliceDimensions)
{
    grid result = {};
    v4 rotation = QuaternionIdentity();
    v4 scale = {1.0f, 1.0f, 1.0f, 1.0f};

    result.modelMat = CreateModelMatrix(scale,
				      rotation,
				      location);
    result.sliceDimensions = sliceDimensions;
    result.dimensions = dimensions;
    result.vertexCountX = result.sliceWidth + 1;
    result.vertexCountZ = result.sliceLength + 1;
    result.resolution = result.vertexCountX * result.vertexCountZ;
    result.gridSize = 0.5f; //idk what this number do figure it out
    return(result);
}
