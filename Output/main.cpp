#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <box2d/box2d.h>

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

class PhysicsWorld {
public:
    PhysicsWorld()
    {
        const b2WorldDef definition = b2DefaultWorldDef();
        world_ = b2CreateWorld(&definition);
        if (!b2World_IsValid(world_)) {
            throw std::runtime_error("Create Box2D world failed");
        }
    }

    ~PhysicsWorld() { b2DestroyWorld(world_); }

    PhysicsWorld(const PhysicsWorld&) = delete;
    PhysicsWorld& operator=(const PhysicsWorld&) = delete;

private:
    b2WorldId world_{};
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

Image load_image(SDL_Renderer* renderer, const std::filesystem::path& path)
{
    const std::string filename = path.string();
    Surface surface{SDL_LoadPNG(filename.c_str()), SDL_DestroySurface};
    require_sdl(static_cast<bool>(surface), "Load " + filename);

    const SDL_FRect bounds{0, 0, static_cast<float>(surface->w), static_cast<float>(surface->h)};
    Texture texture{SDL_CreateTextureFromSurface(renderer, surface.get()), SDL_DestroyTexture};
    require_sdl(static_cast<bool>(texture), "Create texture for " + filename);
    return {std::move(texture), bounds};
}

class Player {
public:
    static constexpr int run_frame_count = 8;

    void advance(double seconds)
    {
        if (running()) {
            x_ += direction_ * speed * seconds;
            run_phase_ = wrap_offset(run_phase_ + run_frames_per_second * seconds, run_frame_count);
        }
    }

    bool set_direction(int direction)
    {
        if (direction == direction_) {
            return false;
        }
        direction_ = direction;
        if (running()) {
            facing_ = direction_ < 0 ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        } else {
            run_phase_ = 0.0;
        }
        return true;
    }

    bool running() const { return direction_ != 0; }
    int run_frame() const { return static_cast<int>(run_phase_); }
    double x() const { return x_; }
    SDL_FlipMode facing() const { return facing_; }

private:
    static constexpr double speed = 300.0;
    static constexpr double run_frames_per_second = 12.0;
    int direction_ = 0;
    double x_ = 0.0;
    double run_phase_ = 0.0;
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
        Uint64 previous = SDL_GetTicksNS();
        for (;;) {
            SDL_Event event{};
            bool received = false;
            if (!player_.running()) {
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
            player_.advance(static_cast<double>(now - previous) / SDL_NS_PER_SECOND);
            previous = now;

            bool redraw = player_.running();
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
            const int direction = SDL_GetKeyboardFocus() == window_.get()
                ? static_cast<int>(keys[SDL_SCANCODE_RIGHT]) - static_cast<int>(keys[SDL_SCANCODE_LEFT])
                : 0;
            if (player_.set_direction(direction) || redraw) {
                draw();
            }
        }
    }

private:
    void load_assets()
    {
        idle_ = load_image(renderer_.get(), asset_directory_ / "player.png");
        const auto run_path = asset_directory_ / "player-run.png";
        run_sheet_ = load_image(renderer_.get(), run_path);
        if (run_sheet_.bounds.w != idle_.bounds.w * Player::run_frame_count ||
            run_sheet_.bounds.h != idle_.bounds.h) {
            throw std::runtime_error("Run sheet must contain eight cells matching the idle image: " +
                                     run_path.string());
        }
        background_ = load_image(renderer_.get(), asset_directory_ / "background.png");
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
        SDL_FRect pose = idle_.bounds;
        const Image& artwork = player_.running() ? run_sheet_ : idle_;
        pose.x = player_.run_frame() * pose.w;
        const float player_width = player_height * pose.w / pose.h;
        const SDL_FRect destination{(screen_width - player_width) * 0.5f,
                                    ground_top - player_height, player_width, player_height};
        require_sdl(SDL_RenderTextureRotated(renderer, artwork.texture.get(), &pose,
                                            &destination, 0, nullptr, player_.facing()),
                    "Draw player");
        require_sdl(SDL_RenderPresent(renderer), "Present frame");
    }

    VideoSession video_;
    PhysicsWorld physics_;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window_{nullptr, SDL_DestroyWindow};
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer_{nullptr, SDL_DestroyRenderer};
    bool vsync_enabled_ = false;
    std::filesystem::path asset_directory_;
    Image idle_;
    Image run_sheet_;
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
