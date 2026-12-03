import std;
import gpu;
#ifdef USE_RENDERDOC
import renderdoc;
#endif

#include <cstddef> // for offsetof

int main()
{
    gpu::Instance instance;

    const std::vector<gpu::PhysDevice> physDevices = instance.physDevices();
    for (const auto &physDevice : physDevices) {
        std::println("Device: {}", physDevice.name());
        std::println("  Type: {}", physDevice.type());
        const auto apiVersion = physDevice.apiVersion();
        std::println("  API version: {}.{}.{}", apiVersion.major, apiVersion.minor, apiVersion.patch);
        std::println("  maxPushConstantsSize: {}", physDevice.maxPushConstantsSize());
        std::println("  maxUniformBufferRange: {}", physDevice.maxUniformBufferRange());
        std::println("  maxStorageBufferRange: {}", physDevice.maxStorageBufferRange());
        std::println("  bufferDeviceAddress: {}", physDevice.bufferDeviceAddress());

        gpu::Device device = physDevice.createDevice();

#ifdef USE_RENDERDOC
        renderdoc::FrameCapture capture(physDevice.name().c_str());
#endif

        constexpr auto kBufferSize = 50;
        gpu::TypedBuffer<float> inBuffer = device.createTypedBuffer<float>(kBufferSize);
        gpu::TypedBuffer<float> outBuffer = device.createTypedBuffer<float>(kBufferSize);

        auto data = inBuffer.map();
        std::iota(data.begin(), data.end(), 1.0f);
        inBuffer.unmap();

        struct PushConstants {
            std::uint32_t bufferSize;
            std::uint64_t inBufferAddr;
            std::uint64_t outBufferAddr;
        } pushConstants = {
            .bufferSize = kBufferSize,
            .inBufferAddr = inBuffer.deviceAddress(),
            .outBufferAddr = outBuffer.deviceAddress()
        };
        static_assert(offsetof(PushConstants, inBufferAddr) == 8);
        static_assert(offsetof(PushConstants, outBufferAddr) == 16);

        gpu::Program program = device.createProgram("devaddr.comp.spv");

        gpu::Pipeline pipeline = program.createPipeline();
        pipeline.pushConstants(pushConstants);

        constexpr auto kWorkgroupSize = 32;
        pipeline.dispatch((kBufferSize + kWorkgroupSize - 1) / kWorkgroupSize);

        std::println("{}", outBuffer.map());
        outBuffer.unmap();
    }
}
