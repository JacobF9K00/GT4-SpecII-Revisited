#include "gt4r/app/picture_check.h"

#include "base/log.h"

#include <algorithm>
#include <string>

namespace gt4r::picture_check {

namespace {
std::string shown;
Uint64 since = 0;
int looks = 0;
bool now = false;
} // namespace

bool frame(const char* page) {
    static constexpr Uint64 kAt[] = {150, 800, 2500, 6000, 12000}; // ms after the page opened
    if (shown != page) {
        LOG_INFO("Picture check: page %s (from %s)", page, shown.empty() ? "none" : shown.c_str());
        shown = page, since = SDL_GetTicks(), looks = 0;
    }
    now = looks < int(SDL_arraysize(kAt)) && SDL_GetTicks() - since >= kAt[looks];
    if (now) ++looks;
    return now;
}
bool looking() { return now; }
void done() { now = false; }

int look(SDL_Renderer* r, const char* step) {
    SDL_ClearError();
    int w = 0, h = 0;
    SDL_GetCurrentRenderOutputSize(r, &w, &h);
    SDL_Rect view{}, clip{};
    SDL_GetRenderViewport(r, &view), SDL_GetRenderClipRect(r, &clip);
    float sx = 0, sy = 0;
    SDL_GetRenderScale(r, &sx, &sy);
    SDL_Surface* read = SDL_RenderReadPixels(r, nullptr);
    SDL_Surface* px = read ? SDL_ConvertSurface(read, SDL_PIXELFORMAT_RGBA32) : nullptr;
    SDL_DestroySurface(read);
    if (!px) {
        LOG_WARN("Picture check: %s: not read (%s)", step, SDL_GetError());
        return -1;
    }
    int top = 0, lit = 0, count = 0;
    long long sum = 0;
    for (int y = 0; y < px->h; y += 4)
        for (int x = 0; x < px->w; x += 4) {
            const Uint8* p = static_cast<const Uint8*>(px->pixels) + y * px->pitch + x * 4;
            const int v = std::max({p[0], p[1], p[2]});
            top = std::max(top, v), sum += v, lit += v > 16, ++count;
        }
    LOG_INFO("Picture check: %s: brightest %d, mean %d, %d %% lit; %dx%d of %dx%d, view %d,%d %dx%d, clip %s %d,%d %dx%d, scale %.2f x %.2f, target %s%s%s", step,
             top, count ? int(sum / count) : 0, count ? lit * 100 / count : 0, px->w, px->h, w, h, view.x, view.y, view.w, view.h,
             SDL_RenderClipEnabled(r) ? "on" : "off", clip.x, clip.y, clip.w, clip.h, double(sx), double(sy), SDL_GetRenderTarget(r) ? "texture" : "window",
             *SDL_GetError() ? ", error: " : "", SDL_GetError());
    SDL_DestroySurface(px);
    return top;
}

} // namespace gt4r::picture_check
