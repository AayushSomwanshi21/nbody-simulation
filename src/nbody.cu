#include <cuda_runtime.h>
#include <cstdio>
#include <vector>
#include <thrust/device_vector.h>
#include <thrust/copy.h>

__global__ void moveKernel(float *positions, int numVertices)
{

    int i = blockDim.x * blockIdx.x + threadIdx.x;
    if (i < numVertices)
    {
        positions[i * 3 + 0] += 0.001f;
        if (positions[i * 3 + 0] > 1.0f)
        {
            positions[i * 3 + 0] = -1.0f;
        }
    }
}

void runKernel(float *h_positions, int numVertices)
{

    thrust::device_vector<float> d_positions(h_positions, h_positions + numVertices * 3);
    int blockSize = 256;
    int gridSize = (numVertices + blockSize - 1) / blockSize;
    moveKernel<<<gridSize, blockSize>>>(thrust::raw_pointer_cast(d_positions.data()), numVertices);
    thrust::copy(d_positions.begin(), d_positions.end(), h_positions);
}