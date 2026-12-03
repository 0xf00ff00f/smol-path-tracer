import pathtracer;

#include <cstdio>
#include <memory>
#include <unistd.h>
#include <print>

int main(int argc, char *argv[])
{
    std::size_t passes = 20;
    std::size_t width = 640;
    std::size_t height = 400;
    std::string outfile{ "output.ppm" };

    const auto usage = [argv] { std::println(stderr, "Usage: {} [-w width] [-h height] [-p passes] [-o outfile] mesh", argv[0]); };

    int opt;
    while ((opt = getopt(argc, argv, "w:h:p:o:")) != -1) {
        switch (opt) {
        case 'w':
            width = std::stoi(optarg);
            break;
        case 'h':
            height = std::stoi(optarg);
            break;
        case 'p':
            passes = std::stoi(optarg);
            break;
        case 'o':
            outfile = optarg;
            break;
        default:
            usage();
            return 1;
        }
    }

    if (optind >= argc) {
        usage();
        return 1;
    }

    const auto mesh = argv[optind];

    PathTracer pathTracer;
    pathTracer.setMesh(loadMesh(mesh));
    pathTracer.setResolution(width, height);

    const auto pixels = pathTracer.render(passes);

    std::unique_ptr<FILE, int (*)(FILE *)> file{ fopen(outfile.c_str(), "wb"), &fclose };
    std::println(file.get(), "P6");
    std::println(file.get(), "{} {}", pathTracer.width(), pathTracer.height());
    std::println(file.get(), "255");
    for (const auto pixel : pixels) {
        constexpr auto kGamma = 1.0f / 2.2f;
        std::fputc(static_cast<int>(std::min(std::powf(pixel.r, kGamma), 1.0f) * 255.0f), file.get());
        std::fputc(static_cast<int>(std::min(std::powf(pixel.g, kGamma), 1.0f) * 255.0f), file.get());
        std::fputc(static_cast<int>(std::min(std::powf(pixel.b, kGamma), 1.0f) * 255.0f), file.get());
    }
}
