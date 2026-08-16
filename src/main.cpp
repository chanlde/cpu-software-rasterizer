#include "application.h"

namespace {

constexpr int kWindowWidth = 960;
constexpr int kWindowHeight = 640;

} // namespace

int main(int, char**) {
    Application application(
        kWindowWidth,
        kWindowHeight,
        "CPU Software Rasterizer"
    );
    return application.run();
}
