#pragma once
#include <cuda_gl_interop.h>

cudaGraphicsResource *registerVBO(unsigned int vbo);

void runKernelInterop(cudaGraphicsResource *resource, int numVertices);

void unregisterVBO(cudaGraphicsResource *resource);

void initSimulation(int numParticles);