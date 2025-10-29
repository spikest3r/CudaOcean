#pragma once
#include "quad.h"

void cudaRunWaveKernel(Vertex* vertices, int n, float t, int rows, int cols);