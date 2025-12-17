// main.cpp
#include <CL/cl.h>
#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>

// Function to read the .cl kernel file into a string
std::string loadKernel(const char* filename) {
    std::ifstream file(filename);
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

int main() {
    const int N = 1024;
    std::vector<float> A(N), B(N), C(N);

    // Initialize input arrays
    for(int i = 0; i < N; i++){
        A[i] = i;
        B[i] = N - i;
    }

    // Platform
    cl_platform_id platform;
    clGetPlatformIDs(1, &platform, nullptr);

    // Device
    cl_device_id device;
    clGetDeviceIDs(platform, CL_DEVICE_TYPE_DEFAULT, 1, &device, nullptr);

    // Context
    cl_context context = clCreateContext(nullptr, 1, &device, nullptr, nullptr, nullptr);

    // Command queue
    cl_command_queue queue = clCreateCommandQueue(context, device, 0, nullptr);

    // Load kernel source
    std::string sourceStr = loadKernel("vector_add_kernel.cl");
    const char* source = sourceStr.c_str();
    size_t sourceSize = sourceStr.size();

    // Program
    cl_program program = clCreateProgramWithSource(context, 1, &source, &sourceSize, nullptr);
    clBuildProgram(program, 1, &device, nullptr, nullptr, nullptr);

    // Kernel
    cl_kernel kernel = clCreateKernel(program, "vector_add", nullptr);

    // Buffers
    cl_mem bufferA = clCreateBuffer(context, CL_MEM_READ_ONLY, N * sizeof(float), nullptr, nullptr);
    cl_mem bufferB = clCreateBuffer(context, CL_MEM_READ_ONLY, N * sizeof(float), nullptr, nullptr);
    cl_mem bufferC = clCreateBuffer(context, CL_MEM_WRITE_ONLY, N * sizeof(float), nullptr, nullptr);

    // Write data to device buffers
    clEnqueueWriteBuffer(queue, bufferA, CL_TRUE, 0, N * sizeof(float), A.data(), 0, nullptr, nullptr);
    clEnqueueWriteBuffer(queue, bufferB, CL_TRUE, 0, N * sizeof(float), B.data(), 0, nullptr, nullptr);

    // Set kernel args
    clSetKernelArg(kernel, 0, sizeof(cl_mem), &bufferA);
    clSetKernelArg(kernel, 1, sizeof(cl_mem), &bufferB);
    clSetKernelArg(kernel, 2, sizeof(cl_mem), &bufferC);
    clSetKernelArg(kernel, 3, sizeof(int), &N);

    // Execute kernel
    size_t globalSize = N;
    clEnqueueNDRangeKernel(queue, kernel, 1, nullptr, &globalSize, nullptr, 0, nullptr, nullptr);

    // Read results
    clEnqueueReadBuffer(queue, bufferC, CL_TRUE, 0, N * sizeof(float), C.data(), 0, nullptr, nullptr);

    // Print first 10 results
    for(int i = 0; i < 10; i++){
        std::cout << "C[" << i << "] = " << C[i] << std::endl;
    }

    // Cleanup
    clReleaseMemObject(bufferA);
    clReleaseMemObject(bufferB);
    clReleaseMemObject(bufferC);
    clReleaseKernel(kernel);
    clReleaseProgram(program);
    clReleaseCommandQueue(queue);
    clReleaseContext(context);

    return 0;
}
// vector_add_kernel.cl