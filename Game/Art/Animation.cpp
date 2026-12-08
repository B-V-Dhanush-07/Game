#include "Game/Art/Animation.hpp"
#include "Game/Art/EffectSprites.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <numbers>

#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/Renderer.hpp"

namespace Art {
namespace {
constexpr float pi = std::numbers::pi_v<float>;
using Point = SDL_FPoint;
constexpr SDL_Color ink{13, 16, 32, 255};
constexpr SDL_Color steel{55, 64, 92, 255};
constexpr SDL_Color rim{120, 136, 166, 255};
constexpr SDL_Color silver{210, 216, 232, 255};
constexpr SDL_Color red{195, 48, 93, 255};

Point operator+(Point a, Point b) { return {a.x + b.x, a.y + b.y}; }
Point operator-(Point a, Point b) { return {a.x - b.x, a.y - b.y}; }
Point operator*(Point p, float n) { return {p.x * n, p.y * n}; }
Point Polar(float distance, float angle) {
    return {std::cos(angle) * distance, std::sin(angle) * distance};
}
SDL_Color Fade(SDL_Color c, float opacity) {
    c.a = static_cast<Uint8>(255 * std::clamp(opacity, 0.0f, 1.0f));
    return c;
}

class Canvas {
public:
    Canvas(Renderer& renderer, const Camera& view, Point origin, float scale = 1.0f, bool right = true, float angle = 0.0f)
        : raw(renderer.GetSDLRenderer()), origin{origin.x - view.x, origin.y - view.y},
          scale(scale), direction(right ? 1.0f : -1.0f), cosine(std::cos(angle)), sine(std::sin(angle)) {}

    ~Canvas() { Flush(); }

    void Form(std::initializer_list<Point> points, SDL_Color color) const {
        const auto first = points.begin();
        for (auto p = first + 1; p + 1 != points.end(); ++p) Triangle(*first, *p, *(p + 1), color);
    }
    void Line(Point a, Point b, float width, SDL_Color color) const {
        const auto delta = b - a;
        const float length = std::hypot(delta.x, delta.y);
        if (length < 0.001f) return;
        const Point side{-delta.y / length * width * 0.5f, delta.x / length * width * 0.5f};
        Form({a + side, b + side, b - side, a - side}, color);
    }
    void Gem(Point p, float w, float h, SDL_Color color) const {
        Form({{p.x, p.y - h}, {p.x + w, p.y}, {p.x, p.y + h}, {p.x - w, p.y}}, color);
    }
    void Glow(Point at, float rx, float ry, SDL_Color core) const {
        constexpr int sides = 12;
        const SDL_Color clear{core.r, core.g, core.b, 0};
        for (int i = 0; i < sides; ++i) {
            const auto edge = [&](int side) {
                const float angle = side * 2.0f * pi / sides;
                return at + Point{rx * std::cos(angle), ry * std::sin(angle)};
            };
            Triangle(at, edge(i), edge(i + 1), core, clear, clear);
        }
    }
    void Arc(Point at, float radius, float start, float end, float width, SDL_Color color) const {
        constexpr int segments = 12;
        Point previous = at + Polar(radius, start);
        for (int i = 1; i <= segments; ++i) {
            const Point next = at + Polar(radius, std::lerp(start, end, i / static_cast<float>(segments)));
            Line(previous, next, width, color);
            previous = next;
        }
    }
private:
    void Triangle(Point a, Point b, Point c, SDL_Color color) const {
        Triangle(a, b, c, color, color, color);
    }
    void Triangle(Point a, Point b, Point c, SDL_Color ca, SDL_Color cb, SDL_Color cc) const {
        const auto vertex = [&](Point p, SDL_Color color) {
            const SDL_FColor tint{color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f};
            const float px = p.x * direction;
            return SDL_Vertex{{origin.x + (px * cosine - p.y * sine) * scale,
                               origin.y + (px * sine + p.y * cosine) * scale}, tint, {}};
        };
        if (count + 3 > static_cast<int>(vertices.size())) Flush();
        vertices[count++] = vertex(a, ca);
        vertices[count++] = vertex(b, cb);
        vertices[count++] = vertex(c, cc);
    }
    void Flush() const {
        if (count > 0) SDL_RenderGeometry(raw, nullptr, vertices.data(), count, nullptr, 0);
        count = 0;
    }
    mutable std::array<SDL_Vertex, 768> vertices;
    mutable int count = 0;
    SDL_Renderer* raw;
    Point origin;
    float scale;
    float direction;
    float cosine, sine;
};

struct Joints {
    float low = 0;
    float lean = 0;
    Point foot{14, 0}, backFoot{-15, 0};
    Point hand{20, -40}, backHand{-18, -39};
    float weapon = -0.56f;
};

Joints Animate(const Pose& pose) {
    Joints j;
    const float t = pose.time;
    const float p = std::clamp(pose.progress, 0.0f, 1.0f);
    switch (pose.motion) {
        case Motion::Idle:
            j.low = 1.5f * std::sin(t * 4.0f);
            break;
        case Motion::Run: {
            const float stride = std::sin(t * 16.0f);
            const float lift = std::cos(t * 16.0f);
            j.lean = 11;
            j.low = 1.8f * std::cos(t * 32.0f);
            j.foot = {30 * stride, -15 * std::max(0.0f, lift)};
            j.backFoot = {-30 * stride, -15 * std::max(0.0f, -lift)};
            j.hand = {14 - 23 * stride, -48};
            j.backHand = {8 + 23 * stride, -45};
            break;
        }
        case Motion::Rise:
            j.lean = 8;
            j.foot = {22, -20};
            j.backFoot = {-20, -7};
            j.hand = {25, -59};
            j.backHand = {-19, -51};
            break;
        case Motion::Fall:
            j.low = -5;
            j.foot = {12, 0};
            j.backFoot = {-21, -12};
            j.hand = {33, -55};
            j.backHand = {-32, -53};
            break;
        case Motion::Land:
            j.low = 13 * (1 - p);
            j.lean = 9 * (1 - p);
            j.hand = {26, -25};
            j.foot = {20, 0};
            break;
        case Motion::Throw: {
            constexpr Point ready{20, -34}, pulled{-26, -63}, released{47, -38}, recovery{20, -40};
            const auto mix = [](Point a, Point b, float t) { return a + (b - a) * t; };
            if (p < 0.25f) {
                const float wind = p / 0.25f;
                j.hand = mix(ready, pulled, wind * (2.0f - wind));
                j.lean = -12.0f * wind;
                j.low = 9.0f * wind;
            } else if (p < ThrowRelease) {
                const float drive = (p - 0.25f) / (ThrowRelease - 0.25f);
                j.hand = mix(pulled, released, drive);
                j.hand.y -= 12.0f * std::sin(drive * pi);
                j.lean = std::lerp(-12.0f, 17.0f, drive);
                j.low = std::lerp(9.0f, 4.0f, drive);
            } else {
                const float follow = (p - ThrowRelease) / (1.0f - ThrowRelease);
                j.hand = mix(released, recovery, follow);
                j.hand.y += 18.0f * std::sin(follow * pi);
                j.lean = 17.0f * (1.0f - follow);
                j.low = 4.0f + 5.0f * std::sin(follow * pi);
            }
            const float stance = std::sin(p * pi);
            j.foot = {14 + 18 * stance, 0};
            j.backFoot = {-15 - 11 * stance, -2 * stance};
            j.backHand = {10 - 38 * p, -49 + 6 * p};
            j.weapon = -0.35f;
            break;
        }
        case Motion::Strike: {
            const auto blend = [](Point a, Point b, float t) { return a + (b - a) * t; };
            constexpr Point ready{20, -38}, coiled{-12, -69}, contact{44, -54}, end{27, -30};
            if (p < 0.22f) {
                const float load = p / 0.22f;
                j.lean = -10 * load;
                j.low = 6 * load;
                j.hand = blend(ready, coiled, load);
                j.weapon = std::lerp(-0.55f, -2.25f, load);
            } else if (p < BladeContact) {
                const float drive = (p - 0.22f) / (BladeContact - 0.22f);
                j.lean = std::lerp(-10.f, 17.f, drive);
                j.low = 6 * (1.0f - drive);
                j.hand = blend(coiled, contact, drive);
                j.weapon = std::lerp(-2.25f, -0.15f, drive);
            } else {
                const float follow = (p - BladeContact) / (1 - BladeContact);
                const float sweep = std::sin(follow * pi);
                j.lean = 17 * (1 - follow);
                j.hand = blend(contact, end, follow) + Point{7 * sweep, 15 * sweep};
                j.weapon = -0.15f + 1.08f * sweep;
                j.low = 4.0f * sweep;
            }
            j.foot = {14 + 17 * std::sin(p * pi), 0};
            j.backFoot = {-16, -3 * p};
            j.backHand = {-18 - 9 * p, -42};
            break;
        }
        case Motion::BowDraw:
            j.lean = -4 * p;
            j.low = 5 * p;
            j.hand = {std::lerp(18.0f, 29.0f, p), std::lerp(-39.0f, -53.0f, p)};
            j.backHand = {17 - 30 * p, -48 - 5 * p};
            j.foot = {16, 0};
            j.backFoot = {-21, 0};
            break;
        case Motion::BowLoose:
            j.lean = -4 * (1 - p);
            j.hand = {29 - 9 * p, -53 + 13 * p};
            j.backHand = {-23 + 9 * p, -51 + 12 * p};
            j.backFoot = {-21 + 6 * p, 0};
            break;
        case Motion::CastGather:
            j.low = 9 * p;
            j.lean = -8 * p;
            j.hand = {20 - 4 * p, -40 - 13 * p};
            j.backHand = {6 - 21 * p, -43 - 9 * p};
            break;
        case Motion::CastRelease:
            j.lean = 16 * (1 - p);
            j.hand = {41 - 21 * p, -55 + 15 * p};
            j.backHand = {-25 + 7 * p, -44 + 5 * p};
            j.backFoot = {-23 + 8 * p, 0};
            break;
        case Motion::Windup:
            j.lean = -10 * p;
            j.low = 6 * p;
            j.hand = {20 - 28 * p, -47 - 32 * p};
            j.backHand = {14, -43};
            j.weapon = -0.8f - 1.0f * p;
            break;
        case Motion::Hurt:
            j.lean = -15 * (1 - p);
            j.low = 8;
            j.hand = {12, -56};
            j.backHand = {-31, -48};
            break;
        case Motion::Severed:
        case Motion::Defeated:
            j.low = 40 * std::min(1.0f, p * 2.0f);
            j.lean = 14;
            j.foot = {26, 0};
            j.backFoot = {-20, -2};
            j.hand = {27, -19};
            j.backHand = {-21, -16};
            j.weapon = 0.62f;
            break;
    }
    return j;
}

void Limb(const Canvas& c, Point joint, Point mid, Point end, float width, bool front) {
    c.Line(joint, mid, width + 3, ink);
    c.Line(mid, end, width, front ? steel : ink);
    if (front) c.Line(mid, mid + (end - mid) * 0.64f, 2, rim);
    c.Gem(end, width * 0.49f, width * 0.45f, ink);
}

void Blade(const Canvas& c, Point hand, float angle, float length, SDL_Color accent) {
    const Point edge = Polar(1, angle), normal = Polar(1, angle + pi * 0.5f);
    Point base = hand + edge * 4;
    Point tip = hand + edge * length;
    c.Form({base - normal * 4, tip - edge * 8 - normal * 3, tip, base + normal * 4}, silver);
    c.Line(base, tip, 1.6f, accent);
    c.Line(hand - normal * 8, hand + normal * 8, 3, rim);
    c.Line(hand - edge * 8, hand, 4, ink);
}

void Equipment(const Canvas& c, Figure figure, Point hand, float angle, const Pose& pose, SDL_Color accent) {
    const float time = pose.time;
    switch (figure) {
        case Figure::Archer: {
            c.Arc(hand + Point{-9, 0}, 27, -1.32f, 1.32f, 3, rim);
            const float tension = pose.motion == Motion::BowDraw ? pose.progress
                : pose.motion == Motion::BowLoose ? std::sin(pose.progress * 42) * std::exp(-pose.progress * 9) * 0.12f : 0.0f;
            const Point nock = hand + Point{-2 - 34 * tension, 0};
            c.Line(hand + Point{-2, -26}, nock, 1.35f, silver);
            c.Line(nock, hand + Point{-2, 26}, 1.35f, silver);
            if (pose.motion == Motion::BowDraw) {
                c.Line(nock, nock + Point{42, 0}, 2, accent);
                c.Gem(nock + Point{41, 0}, 4, 2.8f, accent);
            }
            break;
        }
        case Figure::Caster: {
            const auto orb = hand + Point{5, -11};
            const float power = pose.motion == Motion::CastGather ? pose.progress
                : pose.motion == Motion::CastRelease ? 0.85f * std::exp(-pose.progress * 8.0f) : 0.17f;
            c.Glow(orb, 11 + 15 * power, 10 + 14 * power, Fade(accent, 0.28f + power * 0.49f));
            c.Arc(orb, 7 + 7 * power, time * 8, time * 8 + 4.6f, 2, accent);
            c.Gem(orb, 3 + 4 * power, 4 + 5 * power, silver);
            break;
        }
        case Figure::Bomber: {
            const auto bomb = hand + Point{2, -4};
            c.Gem(bomb, 11, 11, steel);
            c.Line(bomb + Point{0, -8}, bomb + Point{-5, -15}, 2, rim);
            c.Gem(bomb + Point{-5, -16}, 3 + std::sin(time * 24), 6, accent);
            break;
        }
        case Figure::Shield:
            c.Form({hand + Point{-6, -24}, hand + Point{13, -17}, hand + Point{13, 13},
                    hand + Point{0, 27}, hand + Point{-11, 11}}, steel);
            c.Gem(hand, 11, 21, rim);
            c.Gem(hand, 4, 12, accent);
            break;
        case Figure::Warden:
            c.Line(hand + Point{0, -30}, hand + Point{0, 21}, 5, rim);
            c.Arc(hand + Point{0, 10}, 18, 0.02f, pi - 0.02f, 6, steel);
            c.Gem(hand + Point{0, -26}, 8, 8, accent);
            break;
        case Figure::BellPriest:
            c.Line(hand + Point{-5, 33}, hand + Point{6, -44}, 5, rim);
            c.Arc(hand + Point{18, -39}, 17, -2.7f, -0.08f, 6, accent);
            c.Gem(hand + Point{7, -45}, 5, 9, silver);
            break;
        case Figure::Hero:
            Blade(c, hand, angle, 22, accent);
            break;
        case Figure::Blade:
        case Figure::Vayun:
            Blade(c, hand, angle, figure == Figure::Vayun ? 49 : 34, accent);
            break;
    }
}
}

namespace {
constexpr float heroScale = 1.27f;

void Sprite(Renderer& renderer, const Camera& camera, const Texture& texture, Point center,
            float width, float opacity, bool right, double angle = 0.0) {
    if (!texture.Get() || opacity <= 0.0f) return;
    const float height = width * texture.GetHeight() / texture.GetWidth();
    const SDL_FRect dest{center.x - camera.x - width * 0.5f,
                         center.y - camera.y - height * 0.5f, width, height};
    SDL_SetTextureAlphaModFloat(texture.Get(), opacity);
    SDL_RenderTextureRotated(renderer.GetSDLRenderer(), texture.Get(), nullptr, &dest, angle,
                             nullptr, right ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL);
    SDL_SetTextureAlphaModFloat(texture.Get(), 1.0f);
}
constexpr SDL_Color elementalLight[] = {
    {255, 103, 42, 255}, {78, 167, 255, 255}, {146, 246, 197, 255},
    {255, 221, 94, 255}, {204, 144, 75, 255},
};
}

SDL_FPoint ThrowHand(const SDL_FRect& box, const Pose& pose) {
    const auto hand = Animate(pose).hand;
    const float scale = heroScale * box.h / 90.0f;
    return {box.x + box.w * 0.5f + (pose.right ? hand.x : -hand.x) * scale,
            box.y + box.h + hand.y * scale};
}

void DrawThrowEnergy(Renderer& renderer, const Camera& camera, const SDL_FRect& box,
                     const Pose& pose, Element element) {
    const auto color = elementalLight[static_cast<unsigned>(element)];
    const Point hand = ThrowHand(box, pose);
    const Canvas c(renderer, camera, hand, 1.0f, pose.right);
    if (pose.progress < ThrowRelease) {
        const float built = pose.progress / ThrowRelease;
        c.Glow({}, 9 + 24 * built, 8 + 18 * built, Fade(color, 0.25f + built * 0.62f));
        c.Arc({}, 11, pose.time * 26, pose.time * 26 + 4.7f, 2.4f, color);
        for (int i = 0; i < 7; ++i) {
            const float angle = pose.time * 8 + i * 0.93f;
            const auto spark = Polar(22 - 11 * built + i * 1.6f, angle);
            c.Line(spark, spark * 0.7f, 1.6f, Fade(color, built * 0.85f));
        }
    } else {
        const float fade = std::max(0.0f, 1.0f - (pose.progress - ThrowRelease) * 5.0f);
        for (int i = 0; i < 7; ++i) {
            auto sample = pose;
            sample.progress = ThrowRelease - i * 0.019f;
            const Point from = ThrowHand(box, sample) - hand;
            c.Glow({pose.right ? from.x : -from.x, from.y}, 12 + fade * 7, 5,
                   Fade(color, fade * (0.46f - i * 0.044f)));
        }
    }
}

void DrawFigure(Renderer& renderer, const Camera& camera, const SDL_FRect& box, Figure figure,
                const Pose& pose, SDL_Color accent, std::optional<Element> uniform) {
    const bool hero = figure == Figure::Hero;
    const bool boss = figure >= Figure::Warden;
    const float scale = boss ? box.h / 90.0f : heroScale;
    if (pose.motion == Motion::Severed) {
        const float t = std::min(pose.progress, 1.0f);
        const float direction = pose.right ? 1.0f : -1.0f;
        const float x = box.x + box.w * 0.5f;
        const float y = box.y + box.h;
        const Canvas lower(renderer, camera, {x - direction * 20.0f * t, y - 7.0f * t},
                           scale, pose.right, direction * t * 1.18f);
        lower.Form({{-15, -35}, {14, -38}, {12, -15}, {-12, -14}}, ink);
        lower.Line({-8, -21}, {-16, 0}, 12, steel);
        lower.Line({9, -22}, {19, -5}, 11, ink);
        lower.Line({-13, -34}, {13, -37}, 3.4f, {135, 23, 45, 255});
        const float flight = 35.0f * std::sin(t * pi);
        const Canvas upper(renderer, camera, {x + direction * 51.0f * t, y - (37.0f * (1 - t) + flight)},
                           scale, pose.right, direction * t * 1.87f);
        upper.Form({{-15, 0}, {14, -3}, {17, -24}, {-13, -28}}, ink);
        upper.Form({{-11, -5}, {10, -8}, {12, -22}, {-10, -25}}, steel);
        upper.Line({9, -22}, {32, -10}, 8, ink);
        upper.Gem({3, -36}, 10, 12, steel);
        upper.Line({7, -36}, {14, -37}, 2, accent);
        upper.Line({-14, -1}, {13, -4}, 3.5f, {174, 40, 60, 255});
        return;
    }
    const bool hunched = figure == Figure::Warden || figure == Figure::BellPriest;
    const Canvas c(renderer, camera, {box.x + box.w * 0.5f, box.y + box.h}, scale, pose.right);
    const auto j = Animate(pose);
    const float heavy = hunched ? 6.0f : 0.0f;
    const Point hip{j.lean * 0.2f, -34 + j.low};
    const Point shoulder{j.lean, -64 + j.low + heavy};
    const Point head = shoulder + Point{hunched ? 5.0f : 1.0f, -11};
    const float flutter = std::sin(pose.time * 11.0f) * 6.0f;
    const float trail = pose.motion == Motion::Run ? 21.0f : 0.0f;

    if (hero || boss || figure == Figure::Caster) {
        const Point tail = shoulder + Point{-31 - trail, 41 + flutter};
        c.Form({shoulder + Point{-4, -3}, shoulder + Point{9, 18}, tail + Point{9, 14}, tail}, ink);
        c.Line(shoulder + Point{-5, 4}, tail, 1.6f, hero ? red : steel);
    }
    Limb(c, hip + Point{-7, 0}, {-12 + j.backFoot.x * 0.38f, -17 + j.backFoot.y * 0.55f + j.low * 0.23f},
         j.backFoot, 12, false);
    Limb(c, hip + Point{7, 0}, {10 + j.foot.x * 0.39f, -19 + j.foot.y * 0.55f + j.low * 0.23f},
         j.foot, 13, true);
    c.Line(j.foot - Point{3, 2}, j.foot + Point{8, -2}, 5, steel);
    Limb(c, shoulder + Point{-12, 7}, shoulder + Point{-23, 17}, j.backHand, 9, false);

    const float width = hunched ? 23.0f : 16.0f;
    c.Form({shoulder + Point{-width, -2}, shoulder + Point{width, 0}, hip + Point{13, 1},
            hip + Point{-14, 2}}, ink);
    c.Form({shoulder + Point{-width + 4, 1}, shoulder + Point{width - 2, 3}, hip + Point{5, -4},
            hip + Point{-11, -4}}, steel);
    c.Line(shoulder + Point{-12, 5}, hip + Point{9, -5}, 3, rim);
    c.Line(hip + Point{-14, -2}, hip + Point{14, -2}, 4, hero ? red : ink);
    c.Gem(hip + Point{3, -2}, 3, 3, accent);
    if (uniform) {
        switch (*uniform) {
            case Element::Fire:
                c.Form({shoulder + Point{-21, -3}, shoulder + Point{19, -5}, hip + Point{13, 2},
                        hip + Point{-14, 4}}, {137, 38, 28, 255});
                c.Line(shoulder + Point{-20, -2}, shoulder + Point{19, -4}, 4, {243, 133, 72, 255});
                c.Form({hip + Point{-10, 0}, hip + Point{13, -3}, hip + Point{5, 24}, hip + Point{-4, 13}}, accent);
                break;
            case Element::Water:
                c.Form({shoulder + Point{-17, -4}, shoulder + Point{17, 0}, hip + Point{12, 18},
                        hip + Point{-21, 23 + flutter}}, {33, 87, 136, 255});
                for (int i = 0; i < 3; ++i)
                    c.Line(shoulder + Point{-13.0f + 8 * i, 5}, hip + Point{-13.0f + 8 * i, 12}, 2, {114, 189, 228, 255});
                break;
            case Element::Wind:
                c.Form({shoulder + Point{-10, -3}, shoulder + Point{16, 1}, hip + Point{9, 6},
                        hip + Point{-13, 9}}, {86, 146, 128, 255});
                c.Form({shoulder + Point{-14, 4}, shoulder + Point{-22 - trail, 11 + flutter},
                        shoulder + Point{-41 - trail, 16 + flutter}, shoulder + Point{-15, 12}}, {185, 236, 211, 255});
                c.Line(shoulder + Point{-9, 2}, hip + Point{10, 2}, 3.5f, {194, 231, 189, 255});
                break;
            case Element::Electric:
                c.Form({shoulder + Point{-22, 1}, shoulder + Point{19, -6}, hip + Point{12, 4},
                        hip + Point{-13, 5}}, {121, 94, 37, 255});
                c.Gem(shoulder + Point{16, 2}, 8, 9, {255, 213, 94, 255});
                c.Gem(shoulder + Point{-17, 4}, 7, 7, {209, 151, 59, 255});
                c.Line(shoulder + Point{7, 6}, shoulder + Point{-3, 18}, 4, {254, 232, 136, 255});
                c.Line(shoulder + Point{-3, 18}, hip + Point{7, 1}, 4, {254, 232, 136, 255});
                break;
            case Element::Mud:
                c.Form({shoulder + Point{-23, 1}, shoulder + Point{22, -1}, hip + Point{16, 9},
                        hip + Point{-16, 8}}, {110, 70, 53, 255});
                for (int i = 0; i < 3; ++i)
                    c.Line(shoulder + Point{-15, 6.0f + i * 8}, shoulder + Point{15, 3.0f + i * 8},
                           4.0f, {187, 132, 86, 255});
                break;
        }
    }
    if (hero) {
        const auto scarf = head + Point{-9, 9};
        c.Line(scarf, scarf + Point{-22 - trail * 0.45f, -3 + flutter * 0.5f}, 5, red);
        c.Line(scarf + Point{-22 - trail * 0.45f, -3 + flutter * 0.5f},
               scarf + Point{-36 - trail, 3 + flutter}, 3, red);
    }

    c.Form({head + Point{-9, -10}, head + Point{5, -13}, head + Point{13, -6},
            head + Point{11, 8}, head + Point{2, 12}, head + Point{-10, 5}}, ink);
    c.Form({head + Point{-8, -9}, head + Point{5, -12}, head + Point{12, -6}, head + Point{2, -3}}, steel);
    if (figure == Figure::BellPriest) {
        c.Form({head + Point{-7, -7}, head + Point{-20, -23}, head + Point{-17, -8}, head + Point{-5, 3}}, rim);
        c.Form({head + Point{6, -7}, head + Point{20, -22}, head + Point{17, -5}, head + Point{7, 3}}, silver);
    } else if (figure == Figure::Vayun) {
        c.Form({head + Point{5, -12}, head + Point{-8, -12}, head + Point{-20, 17 + flutter}, head + Point{-3, 9}}, silver);
    } else if (figure == Figure::Warden) {
        c.Gem(head + Point{-6, -11}, 5, 12, steel);
        c.Gem(head + Point{7, -12}, 5, 11, steel);
    }
    c.Line(head + Point{1, -1}, head + Point{10, -2}, 3, uniform ? silver : accent);
    if (pose.motion == Motion::Windup)
        c.Line(head + Point{-4, 0}, head + Point{19, -2}, 2, Fade(accent, pose.progress * 0.73f));
    Limb(c, shoulder + Point{11, 4}, shoulder + Point{13 + j.hand.x * 0.21f, 16}, j.hand, 10, true);
    if (!hero || pose.motion != Motion::Throw)
        Equipment(c, figure, j.hand, j.weapon, pose, accent);
}

void DrawProjectile(Renderer& renderer, const Camera& camera, const SDL_FRect& box,
                    float direction, float time, std::optional<Element> element, bool friendly, const EffectSprites* sprites, WeaponEffect weapon, float verticalSpeed) {
    constexpr SDL_Color colors[] = {{255,103,42,255}, {78,167,255,255}, {146,246,197,255},
                                    {255,221,94,255}, {204,144,75,255}};
    const auto tint = element ? colors[static_cast<unsigned>(*element)] : SDL_Color{189,115,255,255};
    const Point center{box.x + box.w * 0.5f, box.y + box.h * 0.5f};
    if (sprites && element) {
        const auto& art = friendly ? sprites->Projectile(*element) : sprites->Enemy(weapon, *element);
        if (art.Get()) {
            const float sign = direction < 0.0f ? -1.0f : 1.0f;
            const bool arrow = !friendly && weapon == WeaponEffect::Arrow;
            const float width = friendly ? 119.0f : arrow ? 93.0f : 57.0f;
            const float anchor = friendly ? 0.41f : arrow ? 0.38f : 0.08f;
            const float angle = std::atan2(verticalSpeed, std::abs(direction));
            const auto tail = center - Point{sign * std::cos(angle), std::sin(angle)} * (width * anchor);
            const float pulse = arrow ? 1.0f : 1.0f + 0.05f * std::sin(time * 39.0f);
            Sprite(renderer, camera, art, tail, width * pulse, 0.97f, direction >= 0.0f,
                   sign * angle * 180.0f / pi + (arrow ? 0.0f : std::sin(time * 23.0f) * 3.2f));
            return;
        }
    }
    const Canvas c(renderer, camera, {box.x + box.w * 0.5f, box.y + box.h * 0.5f},
                   friendly ? 1.35f : 1.0f, direction >= 0.0f);
    if (friendly) {
        c.Glow({-3, 0}, 48, 16, Fade(tint, 0.31f));
        c.Line({22, 0}, {-51, 0}, 2.2f, Fade(tint, 0.54f));
        c.Line({16, -0.8f}, {-12, -0.8f}, 1.1f, Fade(silver, 0.85f));
    }
    for (int i = 0; i < 4; ++i) {
        const float x = -13.0f - i * 7.0f;
        const float y = std::sin(time * 18.0f + i * 1.7f) * (3 + i);
        c.Gem({x, y}, 12 - i, 2 + i * 0.45f, Fade(tint, 0.62f - i * 0.12f));
    }
    if (friendly) {
        c.Arc({}, 9, time * 18, time * 18 + 5.2f, 3, tint);
        c.Arc({}, 6, time * 18, time * 18 + 2.1f, 2, silver);
    } else {
        c.Gem({}, 13, 7, tint);
        c.Gem({4, 0}, 6, 3, silver);
    }
    if (!element) {
        c.Arc({}, 15, time * -8, time * -8 + 3.6f, 2, Fade(tint, 0.55f));
        return;
    }
    switch (*element) {
        case Element::Fire:
            c.Glow({-7, 0}, 42, 23, {249, 81, 29, 116});
            c.Glow({1, 0}, 22, 15, {255, 141, 46, 182});
            for (int i = 0; i < 9; ++i) {
                const float f = i / 8.0f;
                const float flutter = std::sin(time * (23 + i * 2) + i * 2) * (4 + f * 7);
                const Point ember{-3 - i * 6.0f, flutter - f * 7};
                c.Glow(ember, 17 - f * 6, 6 + f * 3,
                       Fade({255, static_cast<Uint8>(177 - i * 11), 49, 255}, 0.8f - f * 0.63f));
                c.Line(ember, ember + Point{-8 - f * 13, -3}, 1.4f, Fade(tint, 0.78f - f * 0.58f));
            }
            c.Glow({4, -1}, 12, 8, {255, 236, 176, 234});
            break;
        case Element::Water:
            c.Glow({-8, 0}, 40, 16, {43, 145, 220, 125});
            for (int i = 0; i < 10; ++i) {
                const float f = i / 9.0f;
                const float curl = std::sin(time * 25 + f * 7.0f) * (4 + f * 6);
                const Point p{-i * 5.4f, curl};
                c.Glow(p, 12, 7 - f * 4, Fade({55, 165, 236, 255}, 0.7f - f * 0.48f));
                c.Line(p + Point{3, -4}, p + Point{-9, -3}, 1.4f, Fade(silver, 0.8f - f * 0.58f));
            }
            c.Arc({-3, 0}, 14, -1.18f, 1.10f, 2.5f, {143, 216, 255, 224});
            c.Glow({2, 0}, 9, 7, {183, 232, 255, 199});
            break;
        case Element::Wind: {
            const float angle = time * 22;
            c.Arc({}, 16, angle, angle + 2.8f, 2, Fade(tint, 0.80f));
            c.Arc({-15, 0}, 10, -angle, -angle + 2.1f, 1, silver);
            break;
        }
        case Element::Electric: {
            const float arc = std::sin(time * 34) * 5.0f;
            c.Line({-26, -7}, {-18, 4 + arc}, 2, tint);
            c.Line({-18, 4 + arc}, {-9, -7 + arc}, 2, tint);
            c.Line({-9, -7 + arc}, {7, 3}, 2, silver);
            break;
        }
        case Element::Mud:
            for (int i = 0; i < 4; ++i)
                c.Gem({-i * 8.0f, std::sin(time * 19 + i * 2) * (4 + i)}, 6 - i, 5 - i * 0.6f, tint);
            break;
    }
}

void DrawSlash(Renderer& renderer, const Camera& camera, Point origin, float radius, bool right,
               float progress, SDL_Color color) {
    const Canvas c(renderer, camera, origin, 1, right);
    const float end = -1.35f + progress * 2.6f;
    c.Arc({}, radius, end - 1.0f, end, 9, Fade(color, 0.36f * (1 - progress)));
    c.Arc({}, radius - 5, end - 0.83f, end, 3, Fade(color, 1 - progress));
    c.Arc({}, radius - 8, end - 0.65f, end, 1.5f, Fade(silver, 1 - progress));
}

void DrawEnemyStrike(Renderer& renderer, const Camera& camera, Point origin, float radius,
                     bool right, float progress, std::optional<Element> element, SDL_Color tint,
                     const EffectSprites* sprites) {
    if (sprites && element && sprites->Enemy(WeaponEffect::Slash, *element).Get()) {
        const float angle = std::lerp(-0.72f, 0.57f, progress);
        const float sign = right ? 1.0f : -1.0f;
        const Point edge = origin + Point{sign * radius * 0.69f * std::cos(angle),
                                          radius * 0.69f * std::sin(angle)};
        Sprite(renderer, camera, sprites->Enemy(WeaponEffect::Slash, *element), edge,
               radius * (1.15f + 0.35f * progress), (1.0f - progress) * 0.89f, right,
               sign * angle * 180.0f / pi);
        return;
    }
    DrawSlash(renderer, camera, origin, radius, right, progress, tint);
}

void DrawEnemyBlast(Renderer& renderer, const Camera& camera, Point origin, float age,
                    bool right, std::optional<Element> element, SDL_Color tint, const EffectSprites* sprites) {
    if (sprites && element && sprites->Enemy(WeaponEffect::Blast, *element).Get()) {
        const float expansion = 1.0f - std::exp(-age * 8.5f);
        Sprite(renderer, camera, sprites->Enemy(WeaponEffect::Blast, *element), origin + Point{0, -12 * expansion},
               64 + expansion * 141, std::max(0.0f, 1.0f - age * 1.54f), right);
    }
    DrawImpact(renderer, camera, origin, element ? StyleFor(element) : ImpactStyle::Fire, age,
               tint, static_cast<unsigned>(std::max(0.0f, origin.x)), right);
}

void DrawBurst(Renderer& renderer, const Camera& camera, Point origin, float progress,
               SDL_Color accent, unsigned seed) {
    const Canvas c(renderer, camera, origin);
    for (int i = 0; i < 10; ++i) {
        const float angle = i * 0.628f + (seed % 49) * 0.13f;
        const float reach = 7.0f + progress * (19 + (i * 17 + seed) % 43);
        const auto p = Polar(reach, angle);
        c.Line(p, p + Polar(14 * (1 - progress), angle), 2, Fade(accent, 1 - progress));
        c.Gem(p, 3.4f * (1 - progress), 4, Fade(silver, 1 - progress));
    }
}

float ImpactLifetime(ImpactStyle style) {
    switch (style) {
        case ImpactStyle::Clash: return 0.32f;
        case ImpactStyle::PassThrough: return 0.22f;
        case ImpactStyle::ScatteredEmbers: return 0.64f;
        case ImpactStyle::Wind:
        case ImpactStyle::Electric: return 0.68f;
        case ImpactStyle::Water:
        case ImpactStyle::Mud: return 0.92f;
        case ImpactStyle::Fire:
        case ImpactStyle::Steam: return 1.12f;
        case ImpactStyle::FannedFire: return 1.38f;
        case ImpactStyle::ChargedWater: return 1.02f;
        case ImpactStyle::MudSpray: return 1.05f;
        case ImpactStyle::Plasma: return 0.98f;
        case ImpactStyle::MoltenClods: return 1.26f;
        case ImpactStyle::MistVortex: return 1.42f;
        case ImpactStyle::ThunderVortex: return 1.08f;
        case ImpactStyle::DustSpiral: return 1.24f;
        case ImpactStyle::GroundedSparks: return 0.91f;
        case ImpactStyle::Blood: return 0.83f;
    }
    return 0.32f;
}

namespace {
bool DrawMixedParticles(const Canvas& c, ImpactStyle style, float age, float p, unsigned seed) {
    const float fade = 1 - p;
    constexpr SDL_Color hot{255, 134, 62, 255};
    constexpr SDL_Color whiteHot{255, 247, 210, 255};
    constexpr SDL_Color coolMist{179, 233, 237, 255};
    constexpr SDL_Color dust{205, 155, 99, 255};
    switch (style) {
        case ImpactStyle::Plasma: {
            c.Glow({}, 24 + 51 * p, 19 + 31 * p, Fade(hot, fade * 0.8f));
            c.Glow({}, 11 + 12 * p, 10 + 9 * p, Fade(whiteHot, fade));
            for (int i = 0; i < 6; ++i) {
                const float angle = i * 1.047f + age * 3;
                const Point root = Polar(7 + 26 * p, angle);
                const Point fork = Polar(24 + 46 * p, angle + 0.25f * std::sin(age * 41 + i));
                const Point tip = Polar(40 + 80 * p, angle - 0.17f);
                c.Line(root, fork, 6, Fade(hot, fade * 0.4f));
                c.Line(root, fork, 1.6f, Fade(whiteHot, fade));
                c.Line(fork, tip, 1.2f, Fade(whiteHot, fade * 0.75f));
            }
            return true;
        }
        case ImpactStyle::MoltenClods:
            for (int i = 0; i < 13; ++i) {
                const float dx = static_cast<int>((seed + i * 29u) % 111u) - 55.0f;
                const float thrust = 39.0f + (i * 19) % 73;
                const Point rock{p * dx * 1.6f, -p * thrust + p * p * 114};
                const float size = (4.5f + i % 4) * (1 - p * 0.55f);
                c.Glow(rock, size * 2.1f, size * 1.6f, Fade(hot, fade * 0.76f));
                c.Gem(rock, size, size * 0.85f, Fade({105, 54, 38, 255}, fade));
                c.Line(rock + Point{-1, -size * 0.6f}, rock + Point{size * 0.6f, 1}, 1.4f,
                       Fade(whiteHot, fade * fade));
                c.Glow(rock + Point{-dx * 0.07f, -14 * p}, size * 2.1f, size * 2.0f,
                       Fade({111, 97, 94, 255}, fade * 0.31f));
            }
            return true;
        case ImpactStyle::MistVortex:
        case ImpactStyle::DustSpiral: {
            const bool mist = style == ImpactStyle::MistVortex;
            const SDL_Color tint = mist ? coolMist : dust;
            for (int i = 0; i < 15; ++i) {
                const float angle = i * 0.83f + age * (mist ? 6.4f : 10.0f);
                const float spread = p * (38 + i * 3.5f);
                const Point bead{spread * std::cos(angle), spread * std::sin(angle) * 0.42f -
                                                            p * (mist ? 40.0f : 29.0f)};
                c.Glow(bead, 9 + p * 15, 7 + p * 10, Fade(tint, fade * (mist ? 0.44f : 0.30f)));
                if (mist)
                    c.Line(bead, bead + Point{3 * std::sin(angle), -6 * fade}, 1.7f, Fade(silver, fade * 0.82f));
                else
                    c.Gem(bead, 3 * fade + 0.4f, 2 * fade + 0.4f, Fade(dust, fade * 0.83f));
            }
            c.Arc({0, -p * 18}, 10 + p * 54, age * 5, age * 5 + 2.7f, 2,
                  Fade(tint, fade * 0.67f));
            return true;
        }
        case ImpactStyle::ThunderVortex:
            for (int i = 0; i < 5; ++i) {
                const float angle = i * 1.7f + age * 12;
                const Point eye{2 * std::sin(angle), -8.0f * i - p * 25};
                const float radius = 16 + p * (28 + i * 8);
                c.Arc(eye, radius, angle, angle + 2.2f, 2.4f,
                      Fade({179, 220, 190, 255}, fade * 0.58f));
                const Point bend = eye + Polar(radius * 0.57f, angle + 0.2f);
                c.Line(eye, bend, 2.6f, Fade({255, 216, 101, 255}, fade));
                c.Line(bend, eye + Polar(radius, angle - 0.28f), 1.5f, Fade(whiteHot, fade));
            }
            return true;
        case ImpactStyle::GroundedSparks:
            c.Glow({0, 10 * p}, 32 + 43 * p, 10 + 2 * p, Fade({255, 195, 77, 255}, fade * 0.52f));
            for (int i = 0; i < 12; ++i) {
                const float direction = i % 2 == 0 ? -1.0f : 1.0f;
                const float distance = direction * (7 + (i * 27) % 89) * p;
                const Point chip{distance, 9 * p - 4 * std::sin(i + age * 21)};
                c.Line(chip, chip + Point{-direction * (6 + 10 * fade), 5}, 2, Fade(whiteHot, fade));
                c.Gem(chip + Point{0, 7}, 3 + i % 3, 3, Fade(dust, fade));
            }
            return true;
        default: return false;
    }
}
}

void DrawImpact(Renderer& renderer, const Camera& camera, Point origin, ImpactStyle style,
                float age, SDL_Color accent, unsigned seed, bool right, const EffectSprites* sprites) {
    const float p = std::clamp(age / ImpactLifetime(style), 0.0f, 1.0f);
    const float fade = 1.0f - p;
    if (style >= ImpactStyle::Plasma) {
        const Canvas c(renderer, camera, origin, 1.0f, right);
        if (DrawMixedParticles(c, style, age, p, seed)) return;
    }
    if (style == ImpactStyle::FannedFire) {
        const Canvas c(renderer, camera, origin, 1, right);
        c.Glow({32 * p, -10 * p}, 29 + 119 * p, 23 + 17 * p,
               Fade({255, 108, 38, 255}, fade * 0.55f));
        if (sprites && sprites->FireWindFrames().Get()) {
            const auto& atlas = sprites->FireWindFrames();
            constexpr float frames = 6;
            const float cell = atlas.GetWidth() / frames;
            constexpr float starts[] = {0.0f, 0.075f, 0.18f, 0.34f, 0.65f, 0.91f, 1.38f};
            int stage = 0;
            while (stage < 5 && age >= starts[stage + 1]) ++stage;
            const auto drawStage = [&](int index, float opacity) {
                constexpr float width = 302;
                const float hotspot = width * 50.0f / 540.0f;
                const float height = width * atlas.GetHeight() / cell;
                const SDL_FRect source{cell * index, 0, cell, static_cast<float>(atlas.GetHeight())};
                const SDL_FRect dest{origin.x - camera.x - (right ? hotspot : width - hotspot),
                                     origin.y - camera.y - height * 0.54f, width, height};
                SDL_SetTextureAlphaModFloat(atlas.Get(), opacity);
                renderer.DrawTexture(atlas, dest, &source, right ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL);
            };
            const float blend = std::clamp((age - starts[stage]) / (starts[stage + 1] - starts[stage]), 0.0f, 1.0f);
            drawStage(stage, fade * std::min(1.0f, (1 - blend) * 2.0f));
            if (stage < 5 && blend > 0.55f)
                drawStage(stage + 1, fade * (blend - 0.55f) * 1.85f);
            SDL_SetTextureAlphaModFloat(atlas.Get(), 1.0f);
        }
        for (int i = 0; i < 16; ++i) {
            const float streak = 18.0f + (seed + i * 67) % 143;
            const Point ember{p * streak, -p * (11 + (i * 29) % 44) + std::sin(p * 5 + i) * p * 14};
            c.Line(ember, ember + Point{12 * fade, -1.5f}, 1.1f + 2 * fade,
                   Fade({255, 184, 93, 255}, fade * (0.5f + 0.04f * (i % 7))));
            if (p < 0.62f)
                c.Glow(ember, 7 + 12 * p, 8 + 10 * p, Fade({249, 98, 28, 255}, (0.62f - p) * 0.5f));
        }
        return;
    }
    if (style == ImpactStyle::ChargedWater || style == ImpactStyle::MudSpray) {
        const auto layer = style == ImpactStyle::ChargedWater ? ImpactStyle::Electric : ImpactStyle::Mud;
        const SDL_Color wet = {87, 173, 243, 255};
        DrawImpact(renderer, camera, origin, ImpactStyle::Water, age, wet, seed, right, sprites);
        DrawImpact(renderer, camera, origin + Point{0, -12 * p}, layer, age * 0.8f,
                   style == ImpactStyle::ChargedWater ? elementalLight[3] : elementalLight[4],
                   seed + 31, right, sprites);
        return;
    }
    if (sprites && static_cast<unsigned>(style) <= static_cast<unsigned>(ImpactStyle::Mud)) {
        constexpr float size[] = {104, 117, 126, 104, 96};
        const auto index = static_cast<unsigned>(style);
        const float expand = 1.0f - std::exp(-age * 10.0f);
        Sprite(renderer, camera, sprites->Impact(static_cast<Element>(style)), origin + Point{0, -11 * expand},
               size[index] * (0.55f + 0.85f * expand), std::max(0.0f, 1.0f - age * 2.3f), right);
    }
    if (style == ImpactStyle::Clash) {
        DrawBurst(renderer, camera, origin, p, accent, seed);
        return;
    }
    const Canvas c(renderer, camera, origin, 1.0f, right);
    if (style == ImpactStyle::Fire || style == ImpactStyle::Steam) {
        const bool steam = style == ImpactStyle::Steam;
        c.Glow({}, 22 + 28 * p, 17 + 10 * p,
               steam ? Fade({190, 218, 231, 255}, fade * 0.3f) : Fade({252, 111, 34, 255}, fade * 0.75f));
        for (int i = 0; i < 11; ++i) {
            const float offset = (static_cast<int>((seed + i * 31) % 47) - 23) * (0.45f + p);
            const float rise = (20 + i * 4) * p + 7 * std::sin(p * 5 + i);
            const Point cloud{offset, -rise};
            c.Glow(cloud, 7 + p * 18, 8 + p * 19,
                   Fade(steam ? SDL_Color{197, 220, 230, 255} : SDL_Color{76, 59, 74, 255},
                        fade * (steam ? 0.52f : 0.48f)));
            if (!steam) {
                const Point ember = cloud + Point{2 * p, 19 * p};
                c.Line(ember, ember + Point{1, 7 * fade}, 1.5f, Fade({255, 167, 70, 255}, fade));
            }
        }
        return;
    }
    if (style == ImpactStyle::Wind || style == ImpactStyle::Electric) {
        for (int i = 0; i < 5; ++i) {
            const float a = i * 1.26f + p * 2;
            if (style == ImpactStyle::Wind) {
                c.Arc({}, 13 + p * (40 + 6 * i), a, a + 1.05f, 2 * fade,
                      Fade(accent, fade * (0.55f + 0.07f * i)));
            } else {
                const float distance = (13 + p * 37 + i * 5) * fade + 4;
                const auto mid = Polar(distance * 0.46f, a + 0.22f * std::sin(age * 58));
                const auto tip = Polar(distance, a - 0.23f);
                c.Line({}, mid, 4, Fade(accent, fade * 0.48f));
                c.Line(mid, tip, 5, Fade(accent, fade * 0.48f));
                c.Line({}, mid, 1.4f, Fade(silver, fade));
                c.Line(mid, tip, 1.4f, Fade(silver, fade));
            }
        }
        return;
    }
    const bool blood = style == ImpactStyle::Blood;
    const bool water = style == ImpactStyle::Water;
    if (water) c.Arc({0, 13}, 9 + 45 * p, -pi + 0.3f, -0.3f, 2.0f * fade, Fade(accent, fade * 0.75f));
    for (int i = 0; i < 15; ++i) {
        const float dx = (static_cast<int>((seed + i * 23) % 73) - (blood ? 14 : 37)) * p * 1.35f;
        const float up = (25 + (i * 19) % 49) * p;
        const Point drop{dx, -up + p * p * 86.0f};
        const SDL_Color tint = blood ? SDL_Color{static_cast<Uint8>(135 + i * 5), 17, 39, 255} : accent;
        if (water) {
            c.Glow(drop, 4.2f * fade + 1, 5.5f * fade + 1, Fade(tint, fade * 0.89f));
            c.Line(drop, drop + Point{-dx * 0.07f, -6 * fade}, 1.7f, Fade(silver, fade * 0.7f));
        } else {
            c.Gem(drop, (blood ? 3.1f : 4.8f) * fade + 0.4f, 3.3f * fade + 0.3f,
                  Fade(tint, fade * 0.99f));
        }
    }
}

void DrawOrderedReaction(Renderer& renderer, const Camera& camera, Point origin,
                         const OrderedReaction& reaction, float age, unsigned seed,
                         const EffectSprites* sprites) {
    const auto core = reaction.Core();
    const float progress = std::clamp(age / ImpactLifetime(core), 0.0f, 1.0f);
    const float playerDirection = reaction.playerRight ? 1.0f : -1.0f;
    const auto playerColor = elementalLight[static_cast<unsigned>(reaction.player)];
    const auto enemyColor = elementalLight[static_cast<unsigned>(reaction.enemy)];
    const bool coreRight = core == ImpactStyle::FannedFire && reaction.enemy == Element::Wind
        ? reaction.enemyRight : reaction.playerRight;
    const auto outcome = reaction.Result();

    const Canvas c(renderer, camera, origin, 1.0f, reaction.playerRight);
    const float fade = 1.0f - progress;
    if (core == ImpactStyle::PassThrough) {
        const float distance = 42.0f * progress;
        c.Line({distance - 14, -3}, {distance, -3}, 2, Fade(playerColor, fade * 0.42f));
        const float enemyDistance = reaction.enemyRight == reaction.playerRight ? distance : -distance;
        c.Line({enemyDistance, 3}, {enemyDistance - std::copysign(14.0f, enemyDistance), 3},
               2, Fade(enemyColor, fade * 0.42f));
        return;
    }
    if (core == ImpactStyle::ScatteredEmbers) {
        for (int i = 0; i < 18; ++i) {
            const float speed = 28.0f + (seed + i * 33) % 102;
            const Point ember{speed * progress, (i - 8) * 5.0f * progress};
            c.Line(ember, ember + Point{-12 * fade, 2}, 2 * fade,
                   Fade(enemyColor, fade * fade));
        }
        c.Arc({52 * progress, 0}, 12 + 27 * progress, -1.1f, 1.1f, 2 * fade, Fade(playerColor, fade));
        return;
    }
    if (reaction.enemy == Element::Electric && reaction.player == Element::Water) {
        const Point end{-124 * progress, 9 * progress};
        DrawImpact(renderer, camera, origin + Point{end.x * playerDirection, end.y}, ImpactStyle::Water,
                   age, playerColor, seed, !reaction.playerRight, sprites);
        DrawChain(renderer, camera, origin, origin + Point{end.x * playerDirection, end.y}, age, fade);
        return;
    }
    if (reaction.enemy == Element::Fire && reaction.player == Element::Mud) {
        DrawImpact(renderer, camera, origin, core, age, playerColor, seed, coreRight, sprites);
        DrawResidue(renderer, camera, origin + Point{22 * progress * playerDirection, 9}, Element::Mud,
                    age, fade, 0.7f);
        return;
    }

    float playerTravel = 32.0f * progress;
    float enemyTravel = -32.0f * progress;
    switch (outcome) {
        case Outcome::Counter:
            playerTravel = 106.0f * progress;
            enemyTravel = 22.0f * progress;
            break;
        case Outcome::Backfire:
            playerTravel = -22.0f * progress;
            enemyTravel = -106.0f * progress;
            break;
        case Outcome::Neutral: break;
        case Outcome::Same:
            playerTravel = -62.0f * progress;
            enemyTravel = 62.0f * progress;
            break;
    }

    // The primary mixed burst retains the physical direction of its wind source.
    DrawImpact(renderer, camera, origin, core, age,
               reaction.enemy == Element::Mud ? enemyColor : playerColor, seed, coreRight, sprites);

    // Each side carries its own element from contact into the aftermath.
    const float lift = std::sin(progress * pi);
    const Point playerWake = origin + Point{playerDirection * (playerTravel - 17.0f), -17.0f * lift};
    const Point enemyWake = origin + Point{playerDirection * (enemyTravel + 17.0f), 12.0f * lift};
    const float playerAge = reaction.enemy == Element::Mud ? age * 2.1f : age;
    if (playerAge < ImpactLifetime(StyleFor(reaction.player)))
        DrawImpact(renderer, camera, playerWake, StyleFor(reaction.player), playerAge, playerColor,
                   seed + 17, reaction.playerRight, sprites);
    if (age < ImpactLifetime(StyleFor(reaction.enemy)))
        DrawImpact(renderer, camera, enemyWake, StyleFor(reaction.enemy), age, enemyColor,
                   seed + 71, reaction.enemyRight, sprites);

    // The breakup retains each element's own motion even after the initial sprites fade.
    const float opacity = std::sin(progress * pi) * (1.0f - 0.55f * progress);
    const auto drawWake = [&](Point wake, Element element, float time) {
        if (element == Element::Fire || element == Element::Water || element == Element::Mud)
            DrawResidue(renderer, camera, wake, element, time, opacity, 0.62f);
    };
    if (reaction.enemy != Element::Mud) drawWake(playerWake, reaction.player, age);
    drawWake(enemyWake, reaction.enemy, age + 0.16f);
}

void DrawResidue(Renderer& renderer, const Camera& camera, Point origin, Element element,
                 float time, float opacity, float scale) {
    const Canvas c(renderer, camera, origin, scale);
    if (element == Element::Fire) {
        c.Glow({0, -7}, 34, 42, Fade({255, 97, 36, 255}, opacity * 0.64f));
        for (int i = 0; i < 7; ++i) {
            const float cycle = std::fmod(time * 2.7f + i * 0.37f, 1.0f);
            const Point ember{(i - 3) * 7.0f + 4 * std::sin(time * 11 + i), 18.0f - cycle * 56};
            c.Glow(ember, 8 + cycle * 3, 11 + cycle * 9, Fade({255, 118, 37, 255}, opacity * (1 - cycle)));
            c.Line(ember, ember + Point{1, -7}, 1.7f, Fade({255, 220, 134, 255}, opacity * (1 - cycle)));
        }
    } else {
        const bool mud = element == Element::Mud;
        const SDL_Color dark = mud ? SDL_Color{91, 54, 36, 255} : SDL_Color{34, 108, 162, 255};
        const SDL_Color light = mud ? SDL_Color{191, 127, 77, 255} : SDL_Color{130, 221, 252, 255};
        c.Glow({0, -1}, mud ? 49.0f : 55.0f, mud ? 10.0f : 7.0f, Fade(dark, opacity));
        for (int i = 0; i < 6; ++i) {
            const float x = -33.0f + i * 13;
            const float phase = std::sin(time * 8 + i);
            c.Glow({x, -3 + phase}, 14, mud ? 7.0f : 3.0f, Fade(dark, opacity * 0.88f));
            c.Line({x - 5, -4 + phase}, {x + 6, -4 + phase}, 1.4f,
                   Fade(light, opacity * (0.3f + 0.14f * phase)));
        }
    }
}

void DrawChain(Renderer& renderer, const Camera& camera, Point start, Point end, float time, float opacity) {
    const Canvas c(renderer, camera, start);
    const Point span = end - start;
    const float length = std::max(1.0f, std::hypot(span.x, span.y));
    const Point across{-span.y / length, span.x / length};
    Point previous{};
    for (int i = 1; i <= 9; ++i) {
        const Point next = span * (i / 9.0f) +
            across * (i == 9 ? 0.0f : 13.0f * std::sin(i * 61.2f + std::floor(time * 35)));
        c.Line(previous, next, 7, Fade({255, 194, 71, 255}, opacity * 0.45f));
        c.Line(previous, next, 2.4f, Fade({255, 244, 190, 255}, opacity));
        previous = next;
    }
    c.Glow(span, 26, 21, Fade({255, 218, 115, 255}, opacity * 0.8f));
}

void DrawSigil(Renderer& renderer, const Camera& camera, Point origin, float radius, float time, SDL_Color color) {
    const Canvas c(renderer, camera, origin, 1, true);
    for (int i = 0; i < 4; ++i) {
        const float angle = time * 1.8f + i * pi * 0.5f;
        c.Arc({}, radius, angle, angle + 1.18f, 1.4f, Fade(color, 0.7f));
        c.Gem(Polar(radius, angle), 2, 4, color);
    }
}
}
