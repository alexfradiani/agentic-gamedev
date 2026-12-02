#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <box2d/box2d.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <numbers>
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
    static constexpr float ball_radius = 0.24f;

    PhysicsWorld() : PhysicsWorld(b2DefaultWorldDef())
    {
        b2BodyDef ground_definition = b2DefaultBodyDef();
        constexpr float ground_half_height = 0.5f;
        ground_definition.type = b2_staticBody;
        ground_definition.position = {0.0f, -ground_half_height};
        const b2BodyId ground = b2CreateBody(world_, &ground_definition);
        const b2Polygon box = b2MakeBox(10.0f, ground_half_height);
        const b2ShapeDef shape_definition = b2DefaultShapeDef();
        if (!b2Body_IsValid(ground) ||
            !b2Shape_IsValid(b2CreatePolygonShape(ground, &shape_definition, &box))) {
            throw std::runtime_error("Create Box2D ground failed");
        }

        b2BodyDef ball_definition = b2DefaultBodyDef();
        ball_definition.type = b2_dynamicBody;
        ball_definition.position = {1.4f, 7.0f};
        ball_ = b2CreateBody(world_, &ball_definition);
        if (!b2Body_IsValid(ball_)) {
            throw std::runtime_error("Create Box2D ball failed");
        }

        const b2Circle circle{{0.0f, 0.0f}, ball_radius};
        const b2ShapeId ball_shape = b2CreateCircleShape(ball_, &shape_definition, &circle);
        if (!b2Shape_IsValid(ball_shape)) {
            throw std::runtime_error("Create Box2D ball shape failed");
        }
        b2Shape_SetRestitution(ball_shape, 0.62f);
        previous_ball_position_ = ball_definition.position;
    }

    ~PhysicsWorld() { b2DestroyWorld(world_); }

    PhysicsWorld(const PhysicsWorld&) = delete;
    PhysicsWorld& operator=(const PhysicsWorld&) = delete;

    bool ball_awake() const { return b2Body_IsAwake(ball_); }

    void advance(double seconds)
    {
        if (!ball_awake()) {
            return;
        }
        // Bound catch-up work after a long stall.
        accumulated_seconds_ += std::min(seconds, 0.25);
        while (accumulated_seconds_ >= step_seconds) {
            previous_ball_position_ = b2Body_GetPosition(ball_);
            b2World_Step(world_, static_cast<float>(step_seconds), 4);
            accumulated_seconds_ -= step_seconds;
        }
    }

    b2Vec2 ball_position() const
    {
        const b2Vec2 current = b2Body_GetPosition(ball_);
        if (!ball_awake()) {
            return current;
        }
        const float fraction = static_cast<float>(accumulated_seconds_ / step_seconds);
        return {std::lerp(previous_ball_position_.x, current.x, fraction),
                std::lerp(previous_ball_position_.y, current.y, fraction)};
    }

private:
    explicit PhysicsWorld(const b2WorldDef& definition) : world_(b2CreateWorld(&definition))
    {
        if (!b2World_IsValid(world_)) {
            throw std::runtime_error("Create Box2D world failed");
        }
    }

    static constexpr double step_seconds = 1.0 / 60.0;
    b2WorldId world_{};
    b2BodyId ball_{};
    b2Vec2 previous_ball_position_{};
    double accumulated_seconds_ = 0.0;
};

using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

constexpr double world_height = 720.0;
constexpr double world_units_per_meter = 100.0;

void draw_circle(SDL_Renderer* renderer, SDL_FPoint center, float radius)
{
    constexpr std::size_t segments = 32;
    static const auto unit_circle = [] {
        std::array<SDL_FPoint, segments + 1> points{};
        for (std::size_t i = 0; i < segments; ++i) {
            const float angle = 2.0f * std::numbers::pi_v<float> * i / segments;
            points[i] = {std::cos(angle), std::sin(angle)};
        }
        points.back() = points.front();
        return points;
    }();

    auto points = unit_circle;
    for (auto& point : points) {
        point = {center.x + point.x * radius, center.y + point.y * radius};
    }
    require_sdl(SDL_RenderLines(renderer, points.data(), static_cast<int>(points.size())),
                "Draw ball outline");
}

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
            const bool scene_moving = player_.running() || physics_.ball_awake();
            if (!scene_moving) {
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
            const double seconds = static_cast<double>(now - previous) / SDL_NS_PER_SECOND;
            player_.advance(seconds);
            physics_.advance(seconds);
            previous = now;

            bool redraw = scene_moving;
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

        const b2Vec2 ball = physics_.ball_position();
        const double pixels_per_meter = world_units_per_meter * pixels_per_unit;
        const float ball_radius = static_cast<float>(PhysicsWorld::ball_radius * pixels_per_meter);
        const SDL_FPoint ball_center{
            static_cast<float>((ball.x * world_units_per_meter - camera_left) * pixels_per_unit),
            ground_top - static_cast<float>(ball.y * pixels_per_meter)};
        if (ball_center.x + ball_radius >= 0 && ball_center.x - ball_radius <= screen_width &&
            ball_center.y + ball_radius >= 0 && ball_center.y - ball_radius <= screen_height) {
            require_sdl(SDL_SetRenderDrawColor(renderer, 230, 230, 230, 255), "Set ball color");
            draw_circle(renderer, ball_center, ball_radius);
        }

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
