#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace {

void require_sdl(bool success, std::string_view operation)
{
    if (!success) {
        throw std::runtime_error(std::string(operation) + ": " + SDL_GetError());
    }
}

class VideoSession {
public:
    VideoSession() { require_sdl(SDL_Init(SDL_INIT_VIDEO), "Initialize SDL video"); }
    ~VideoSession() { SDL_Quit(); }

    VideoSession(const VideoSession&) = delete;
    VideoSession& operator=(const VideoSession&) = delete;
};

using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

constexpr double world_height = 720.0;

double wrap_offset(double position, double period)
{
    const double offset = std::fmod(position, period);
    return offset < 0 ? offset + period : offset;
}

struct Image {
    Texture texture{nullptr, SDL_DestroyTexture};
    SDL_FRect bounds{};
};

SDL_FRect visible_bounds(SDL_Surface* surface)
{
    // Faint stray pixels outside the sketch should not determine its baseline.
    constexpr Uint8 minimum_visible_alpha = 8;
    require_sdl(SDL_LockSurface(surface), "Lock player image");
    int left = surface->w;
    int top = surface->h;
    int right = 0;
    int bottom = 0;
    const auto* pixels = static_cast<const Uint8*>(surface->pixels);
    for (int y = 0; y < surface->h; ++y) {
        const auto* row = pixels + static_cast<std::size_t>(y) * surface->pitch;
        for (int x = 0; x < surface->w; ++x) {
            if (row[static_cast<std::size_t>(x) * 4 + 3] >= minimum_visible_alpha) {
                left = std::min(left, x);
                top = std::min(top, y);
                right = std::max(right, x + 1);
                bottom = y + 1;
            }
        }
    }
    SDL_UnlockSurface(surface);
    return {static_cast<float>(left), static_cast<float>(top),
            static_cast<float>(right - left), static_cast<float>(bottom - top)};
}

Image load_image(SDL_Renderer* renderer, const std::filesystem::path& path, bool trim_transparency)
{
    const std::string filename = path.string();
    Surface surface{SDL_LoadPNG(filename.c_str()), SDL_DestroySurface};
    require_sdl(static_cast<bool>(surface), "Load " + filename);

    SDL_FRect bounds{0, 0, static_cast<float>(surface->w), static_cast<float>(surface->h)};
    if (trim_transparency) {
        Surface rgba{SDL_ConvertSurface(surface.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface};
        require_sdl(static_cast<bool>(rgba), "Convert " + filename);
        bounds = visible_bounds(rgba.get());
        if (bounds.w <= 0 || bounds.h <= 0) {
            throw std::runtime_error("Player image has no visible pixels: " + filename);
        }
    }

    Texture texture{SDL_CreateTextureFromSurface(renderer, surface.get()), SDL_DestroyTexture};
    require_sdl(static_cast<bool>(texture), "Create texture for " + filename);
    return {std::move(texture), bounds};
}

class Player {
public:
    void advance(int direction, double seconds)
    {
        if (direction != 0) {
            x_ += direction * speed * seconds;
            facing_ = direction < 0 ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        }
    }

    double x() const { return x_; }
    SDL_FlipMode facing() const { return facing_; }

private:
    static constexpr double speed = 300.0;
    double x_ = 0.0;
    SDL_FlipMode facing_ = SDL_FLIP_NONE;
};

class Game {
public:
    Game()
    {
        window_.reset(SDL_CreateWindow("Game Prototype", 800, 600,
                                       SDL_WINDOW_FULLSCREEN | SDL_WINDOW_HIGH_PIXEL_DENSITY));
        require_sdl(static_cast<bool>(window_), "Create fullscreen window");
        renderer_.reset(SDL_CreateRenderer(window_.get(), nullptr));
        require_sdl(static_cast<bool>(renderer_), "Create renderer");
        vsync_enabled_ = SDL_SetRenderVSync(renderer_.get(), 1);

        const char* base_path = SDL_GetBasePath();
        require_sdl(base_path != nullptr, "Get executable directory");
        asset_directory_ = std::filesystem::path(base_path) / "Assets";
        load_assets();
    }

    void run()
    {
        draw();
        int direction = 0;
        Uint64 previous = SDL_GetTicksNS();
        for (;;) {
            SDL_Event event{};
            bool received = false;
            if (direction == 0) {
                require_sdl(SDL_WaitEvent(&event), "Wait for input");
                received = true;
            } else {
                if (!vsync_enabled_) {
                    constexpr Uint64 frame_interval = SDL_NS_PER_SECOND / 60;
                    const Uint64 elapsed = SDL_GetTicksNS() - previous;
                    if (elapsed < frame_interval) {
                        SDL_DelayPrecise(frame_interval - elapsed);
                    }
                }
                received = SDL_PollEvent(&event);
            }

            const Uint64 now = SDL_GetTicksNS();
            player_.advance(direction, static_cast<double>(now - previous) / SDL_NS_PER_SECOND);
            previous = now;

            bool redraw = direction != 0;
            while (received) {
                switch (event.type) {
                case SDL_EVENT_QUIT:
                case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                    return;
                case SDL_EVENT_KEY_DOWN:
                    if (event.key.key == SDLK_ESCAPE) {
                        return;
                    }
                    break;
                case SDL_EVENT_RENDER_DEVICE_RESET:
                    load_assets();
                    redraw = true;
                    break;
                case SDL_EVENT_WINDOW_EXPOSED:
                case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
                    redraw = true;
                    break;
                }
                received = SDL_PollEvent(&event);
            }

            const bool* keys = SDL_GetKeyboardState(nullptr);
            direction = SDL_GetKeyboardFocus() == window_.get()
                ? static_cast<int>(keys[SDL_SCANCODE_RIGHT]) - static_cast<int>(keys[SDL_SCANCODE_LEFT])
                : 0;
            if (redraw) {
                draw();
            }
        }
    }

private:
    void load_assets()
    {
        sprite_ = load_image(renderer_.get(), asset_directory_ / "player.png", true);
        background_ = load_image(renderer_.get(), asset_directory_ / "background.png", false);
    }

    void draw()
    {
        auto* renderer = renderer_.get();
        int width = 0;
        int height = 0;
        require_sdl(SDL_GetRenderOutputSize(renderer, &width, &height), "Get render size");
        if (width <= 0 || height <= 0) {
            return;
        }

        const float screen_width = static_cast<float>(width);
        const float screen_height = static_cast<float>(height);
        const float ground_top = screen_height * 0.90f;
        const double pixels_per_unit = screen_height / world_height;
        const float tile_scale = ground_top / background_.bounds.h;
        const double scene_width = screen_width / pixels_per_unit;
        const double tile_world_width = background_.bounds.w * tile_scale / pixels_per_unit;
        const double camera_left = player_.x() - scene_width * 0.5;
        const double phase = wrap_offset(camera_left, tile_world_width);

        const float tile_start = -static_cast<float>(phase * pixels_per_unit);
        const SDL_FRect backdrop{tile_start, 0, screen_width - tile_start, ground_top};
        require_sdl(SDL_RenderTextureTiled(renderer, background_.texture.get(), nullptr,
                                          tile_scale, &backdrop),
                    "Draw background");

        const SDL_FRect ground{0, ground_top, screen_width, screen_height - ground_top};
        require_sdl(SDL_SetRenderDrawColor(renderer, 46, 46, 46, 255), "Set ground color");
        require_sdl(SDL_RenderFillRect(renderer, &ground), "Draw ground");

        constexpr double mark_spacing = 64.0;
        const float spacing = static_cast<float>(mark_spacing * pixels_per_unit);
        const float first_mark = static_cast<float>(
            wrap_offset(-camera_left, mark_spacing) * pixels_per_unit);
        const float mark_bottom = ground_top + ground.h * 0.3f;
        require_sdl(SDL_SetRenderDrawColor(renderer, 91, 91, 91, 255), "Set ground mark color");
        for (float x = first_mark; x < screen_width; x += spacing) {
            require_sdl(SDL_RenderLine(renderer, x, ground_top, x, mark_bottom),
                        "Draw ground mark");
        }
        require_sdl(SDL_SetRenderDrawColor(renderer, 155, 155, 155, 255), "Set ground edge color");
        require_sdl(SDL_RenderLine(renderer, 0, ground_top, screen_width, ground_top),
                    "Draw ground edge");

        const float player_height = screen_height * 0.16f;
        const float player_width = player_height * sprite_.bounds.w / sprite_.bounds.h;
        const SDL_FRect destination{(screen_width - player_width) * 0.5f,
                                    ground_top - player_height, player_width, player_height};
        require_sdl(SDL_RenderTextureRotated(renderer, sprite_.texture.get(), &sprite_.bounds,
                                            &destination, 0, nullptr, player_.facing()),
                    "Draw player");
        require_sdl(SDL_RenderPresent(renderer), "Present frame");
    }

    VideoSession video_;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window_{nullptr, SDL_DestroyWindow};
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer_{nullptr, SDL_DestroyRenderer};
    bool vsync_enabled_ = false;
    std::filesystem::path asset_directory_;
    Image sprite_;
    Image background_;
    Player player_;
};

} // namespace

int main(int, char**)
{
    try {
        Game game;
        game.run();
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
