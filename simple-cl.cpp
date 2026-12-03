import std;
import gpu;
#ifdef USE_RENDERDOC
import renderdoc;
#endif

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

        constexpr std::uint32_t kBufferSize = 50;
        auto aBuffer = device.createArrayBuffer<float>(kBufferSize);
        auto bBuffer = device.createArrayBuffer<float>(kBufferSize);
        auto cBuffer = device.createArrayBuffer<float>(kBufferSize);

        struct Params {
            std::uint32_t count;
        };
        auto paramsBuffer = device.createBuffer<Params>(gpu::BufferUsage::Uniform);

        {
            auto data = aBuffer.map();
            std::iota(data.begin(), data.end(), 1.0f);
            aBuffer.unmap();
        }

        {
            auto data = bBuffer.map();
            std::ranges::fill(data, 1000.0f);
            bBuffer.unmap();
        }

        auto *params = paramsBuffer.map();
        params->count = kBufferSize;
        paramsBuffer.unmap();

        gpu::Program program = device.createProgram("simple.cl.spv");

        gpu::Pipeline pipeline = program.createPipeline("vector_add");
        pipeline.bind(0, aBuffer);
        pipeline.bind(1, bBuffer);
        pipeline.bind(2, cBuffer);
        pipeline.bind(3, paramsBuffer);

        constexpr auto kWorkgroupSize = 32;
        pipeline.dispatch((kBufferSize + kWorkgroupSize - 1) / kWorkgroupSize);

        std::println("{}", cBuffer.map());
        cBuffer.unmap();
    }
}
