
#include "cuda_runtime.h"
#include "device_launch_parameters.h"
#include <cmath>
#include <stdio.h>
#include "quad.h"
#include "kernel.h"

#define M_PI 3.14159265358979323846

__device__ float2 normalize(float2 v) {
    float len = sqrtf(v.x * v.x + v.y * v.y);
    if (len > 0.00001f)
        return make_float2(v.x / len, v.y / len);
    return make_float2(0.0f, 0.0f);
}


__global__ void updateGerstnerWave(Vertex* vertices, int n, float t) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= n) return;

    float x = vertices[i].ogPosition.x;
    float z = vertices[i].ogPosition.z;

    const int NUM_WAVES = 4;
    const float amplitude[NUM_WAVES] = { 0.12f, 0.06f, 0.08f, 0.04f };
    const float wavelength[NUM_WAVES] = { 2.0f, 1.5f, 0.8f, 3.0f };
    const float speed[NUM_WAVES] = { 1.2f, 1.6f, 0.9f, 2.1f };
    const float steepness[NUM_WAVES] = { 0.5f, 0.4f, 0.6f, 0.3f };
    const float2 waveDir[NUM_WAVES] = {
        {1.0f, 0.0f},
        {0.7f, 0.7f},
        {-0.6f, 0.8f},
        {0.2f, -1.0f}
    };

    float3 disp = make_float3(0.0f, 0.0f, 0.0f);

    for (int w = 0; w < NUM_WAVES; ++w) {
        float2 D = normalize(waveDir[w]);
        float k = 2.0f * M_PI / wavelength[w];
        float phase = k * (D.x * x + D.y * z) + speed[w] * t;
        float Qi = steepness[w] / (k * amplitude[w] * NUM_WAVES);

        disp.x += Qi * amplitude[w] * D.x * cosf(phase);
        disp.z += Qi * amplitude[w] * D.y * cosf(phase);
        disp.y += amplitude[w] * sinf(phase);
    }

    vertices[i].position.x = x + disp.x;
    vertices[i].position.y = disp.y;
    vertices[i].position.z = z + disp.z;
}

__global__ void computeNormals(Vertex* vertices, int rows, int cols) {
    int i = blockIdx.y * blockDim.y + threadIdx.y;
    int j = blockIdx.x * blockDim.x + threadIdx.x;

    if (i >= rows || j >= cols) return;

    int idx = i * cols + j;

    int idx_left = (j > 0) ? idx - 1 : idx;
    int idx_right = (j < cols - 1) ? idx + 1 : idx;
    int idx_up = (i > 0) ? idx - cols : idx;
    int idx_down = (i < rows - 1) ? idx + cols : idx;

    glm::vec3 dx = vertices[idx_right].position - vertices[idx_left].position;
    glm::vec3 dz = vertices[idx_down].position - vertices[idx_up].position;

    glm::vec3 normal;
    normal.x = dz.y * dx.z - dz.z * dx.y;
    normal.y = dz.z * dx.x - dz.x * dx.z;
    normal.z = dz.x * dx.y - dz.y * dx.x;

    float len = sqrtf(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    if (len > 0.00001f) {
        normal.x /= len; normal.y /= len; normal.z /= len;
    }
    else {
        normal = glm::vec3(0.f, 1.f, 0.f);
    }

    vertices[idx].normal = normal;
}

void cudaRunWaveKernel(Vertex* vertices, int n, float t, int rows, int cols) {
    int threads = 256;
    int blocks = (n + threads - 1) / threads;

    updateGerstnerWave << <blocks, threads >> > (vertices, n, t);
    computeNormals << <blocks, threads >> > (vertices, rows, cols);
}