#include <cuda_runtime.h>
#include <cstdio>
#include <glad/glad.h>
#include <cuda_gl_interop.h>
#include <vector>
#include <thrust/device_vector.h>

__device__ const float dt = 0.0001f;
__device__ const float G = 1.0f;
__device__ const float SOFTENING = 0.01f;

thrust::device_vector<float> d_VelocityMass;

__global__ void computeForcesKernel(float *positions, float *velocities, int numVertices)
{

    int i = blockDim.x * blockIdx.x + threadIdx.x;
    extern __shared__ float tile[];

    float ax = 0.0f, ay = 0.0f, az = 0.0f;

    for (int tileStart = 0; tileStart < numVertices; tileStart += blockDim.x)
    {
        int loadIndex = tileStart + threadIdx.x;

        if (loadIndex < numVertices)
        {
            // load velocities
            tile[threadIdx.x * 4 + 0] = positions[loadIndex * 3 + 0];
            tile[threadIdx.x * 4 + 1] = positions[loadIndex * 3 + 1];
            tile[threadIdx.x * 4 + 2] = positions[loadIndex * 3 + 2];
            tile[threadIdx.x * 4 + 3] = velocities[loadIndex * 4 + 3]; // load mass
        }
        else
        {
            // out of range habdling
            tile[threadIdx.x * 4 + 0] = 0.0f;
            tile[threadIdx.x * 4 + 1] = 0.0f;
            tile[threadIdx.x * 4 + 2] = 0.0f;
            tile[threadIdx.x * 4 + 3] = 0.0f;
        }

        __syncthreads();

        if (i < numVertices)
        {
            for (int k = 0; k < blockDim.x; k++)
            {
                // the actual global index of the particle in the tile
                int j = tileStart + k;

                if (j < numVertices && j != i)
                {

                    float dx = tile[k * 4 + 0] - positions[i * 3 + 0];
                    float dy = tile[k * 4 + 1] - positions[i * 3 + 1];
                    float dz = tile[k * 4 + 2] - positions[i * 3 + 2];

                    float dist = dx * dx + dy * dy + dz * dz + SOFTENING;
                    float inv_dist = rsqrtf(dist);
                    float inv_dist3 = inv_dist * inv_dist * inv_dist;

                    float mass_j = tile[k * 4 + 3];

                    ax += G * mass_j * dx * inv_dist3;
                    ay += G * mass_j * dy * inv_dist3;
                    az += G * mass_j * dz * inv_dist3;
                }
            }
        }

        __syncthreads();
    }

    if (i < numVertices)
    {
        velocities[i * 4 + 0] += ax * dt;
        velocities[i * 4 + 1] += ay * dt;
        velocities[i * 4 + 2] += az * dt;
    }
}

__global__ void updatePositionsKernel(float *positions, float *velocities, int numVertices)
{

    int i = blockDim.x * blockIdx.x + threadIdx.x;

    if (i < numVertices)
    {
        positions[i * 3 + 0] += velocities[i * 4 + 0] * dt;
        positions[i * 3 + 1] += velocities[i * 4 + 1] * dt;
        positions[i * 3 + 2] += velocities[i * 4 + 2] * dt;
    }
}

cudaGraphicsResource *registerVBO(unsigned int vbo)
{

    cudaGraphicsResource *resource;
    cudaGraphicsGLRegisterBuffer(&resource, vbo, cudaGraphicsRegisterFlagsNone);
    return resource;
}

void initSimulation(int numParticles)
{

    std::vector<float> h_VelocityMass;

    for (int i = 0; i < numParticles; i++)
    {
        h_VelocityMass.push_back(0.0f);
        h_VelocityMass.push_back(0.0f);
        h_VelocityMass.push_back(0.0f);
        h_VelocityMass.push_back(1.0f);
    }

    d_VelocityMass = h_VelocityMass;
}

void runKernelInterop(cudaGraphicsResource *resource, int numVertices)
{

    cudaGraphicsMapResources(1, &resource, 0);

    float *d_positions = nullptr;
    size_t numBytes = 0;
    cudaGraphicsResourceGetMappedPointer((void **)&d_positions, &numBytes, resource);
    int blockSize = 256;
    int gridSize = (numVertices + blockSize - 1) / blockSize;

    float *d_velocities = thrust::raw_pointer_cast(d_VelocityMass.data());
    computeForcesKernel<<<gridSize, blockSize, blockSize * 4 * sizeof(float)>>>(d_positions, d_velocities, numVertices);
    updatePositionsKernel<<<gridSize, blockSize>>>(d_positions, d_velocities, numVertices);

    cudaGraphicsUnmapResources(1, &resource, 0);
}

void unregisterVBO(cudaGraphicsResource *resource)
{
    cudaGraphicsUnregisterResource(resource);
}