#include <cuda_runtime.h>
#include <cstdio>
#include <glad/glad.h>
#include <cuda_gl_interop.h>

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

cudaGraphicsResource *registerVBO(unsigned int vbo)
{

    cudaGraphicsResource *resource;
    cudaGraphicsGLRegisterBuffer(&resource, vbo, cudaGraphicsRegisterFlagsNone);
    return resource;
}

void runKernelInterop(cudaGraphicsResource *resource, int numVertices)
{

    cudaGraphicsMapResources(1, &resource, 0);

    float *d_positions = nullptr;
    size_t numBytes = 0;
    cudaGraphicsResourceGetMappedPointer((void **)&d_positions, &numBytes, resource);
    // thrust::device_vector<float> d_positions(h_positions, h_positions + numVertices * 3);
    int blockSize = 256;
    int gridSize = (numVertices + blockSize - 1) / blockSize;
    moveKernel<<<gridSize, blockSize>>>(d_positions, numVertices);
    // thrust::copy(d_positions.begin(), d_positions.end(), h_positions);
    cudaGraphicsUnmapResources(1, &resource, 0);
}

void unregisterVBO(cudaGraphicsResource *resource)
{
    cudaGraphicsUnregisterResource(resource);
}