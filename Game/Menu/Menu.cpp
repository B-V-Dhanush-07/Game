#include "Game/Menu/Menu.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include "Engine/Input/Input.hpp"
#include "Game/Campaign/Draw.hpp"
#include "Game/Campaign/Chapter.hpp"
#include "Game/Menu/GlyphWidths.hpp"

namespace {
using CampaignDraw::Rect;
constexpr SDL_Color paper{237, 239, 247, 255};
constexpr SDL_Color dim{159, 172, 194, 255};
constexpr SDL_Color accent{242, 201, 143, 255};
constexpr SDL_Color muted{105, 117, 142, 255};

bool Contains(SDL_FPoint point, SDL_FRect box) {
    return point.x >= box.x && point.x < box.x + box.w && point.y >= box.y && point.y < box.y + box.h;
}

void Icon(Renderer& renderer, float x, float y, SDL_Color color) {
    auto* raw = renderer.GetSDLRenderer();
    SDL_SetRenderDrawColor(raw, color.r, color.g, color.b, color.a);
    SDL_RenderLine(raw, x - 6, y, x, y - 6);
    SDL_RenderLine(raw, x, y - 6, x + 6, y);
    SDL_RenderLine(raw, x + 6, y, x, y + 6);
    SDL_RenderLine(raw, x, y + 6, x - 6, y);
}
}

void Menu::Load(Renderer& renderer) {
    font.Load(renderer.GetSDLRenderer(), "Assets/Menu/Interface.png");
    title.Load(renderer.GetSDLRenderer(), "Assets/Menu/Title.png");
}

void Menu::Shutdown() {
    font.Destroy();
    title.Destroy();
}

void Menu::OpenTitle() {
    pause = false;
    Show(Screen::Main);
}

void Menu::OpenPause() {
    pause = true;
    Show(Screen::Main);
}

void Menu::Show(Screen next) {
    if (screen == Screen::Main) parentSelection = selection;
    screen = next;
    selection = 0;
}

void Menu::Back() {
    screen = Screen::Main;
    selection = parentSelection;
}

std::vector<Menu::Row> Menu::Rows(const MenuContext& context) const {
    switch (screen) {
        case Screen::Controls: return {{Entry::Back, "Back"}};
        case Screen::Settings: return {
            {Entry::Volume, "Music volume", "Left or right to adjust"},
            {Entry::Fullscreen, "Fullscreen"},
            {Entry::Back, "Back"},
        };
        case Screen::ConfirmNew: return {{Entry::ConfirmNew, "Begin new game"}, {Entry::Back, "Cancel"}};
        case Screen::ConfirmExit: return {{Entry::ConfirmExit, "Return to title"}, {Entry::Back, "Cancel"}};
        case Screen::Main:
            if (pause) return {
                {Entry::Resume, "Resume"},
                {Entry::Settings, "Settings"},
                {Entry::Controls, "Controls"},
                {Entry::ReturnToTitle, "Return to title"},
                {Entry::Quit, "Quit game"},
            };
            return {
                {Entry::Continue, "Continue", context.savedChapter ? nullptr : "No saved chapter", context.savedChapter.has_value()},
                {Entry::NewGame, "New Game"},
                {Entry::Training, "Combat Trial"},
                {Entry::Settings, "Settings"},
                {Entry::Controls, "Controls"},
                {Entry::Quit, "Quit game"},
            };
    }
    return {};
}

SDL_FRect Menu::RowRect(int index) const {
    const bool center = pause || screen != Screen::Main;
    const float top = screen == Screen::Controls ? 558.0f : center ? 304.0f : 288.0f;
    return {center ? 385.0f : 75.0f, top + index * 54.0f, center ? 510.0f : 410.0f, 46.0f};
}

MenuAction Menu::Activate(Entry entry, int adjustment, const MenuContext& context) {
    switch (entry) {
        case Entry::Continue: return MenuAction::Continue;
        case Entry::NewGame:
            if (!context.savedChapter) return MenuAction::NewGame;
            Show(Screen::ConfirmNew);
            selection = 1;
            break;
        case Entry::Training: return MenuAction::Training;
        case Entry::Resume: return MenuAction::Resume;
        case Entry::Controls: Show(Screen::Controls); break;
        case Entry::Settings: Show(Screen::Settings); break;
        case Entry::Volume: return adjustment < 0 ? MenuAction::VolumeDown : MenuAction::VolumeUp;
        case Entry::Fullscreen: return MenuAction::Fullscreen;
        case Entry::ReturnToTitle:
            if (context.training) return MenuAction::ReturnToTitle;
            Show(Screen::ConfirmExit);
            selection = 1;
            break;
        case Entry::Quit: return MenuAction::Quit;
        case Entry::Back: Back(); break;
        case Entry::ConfirmNew: return MenuAction::NewGame;
        case Entry::ConfirmExit: return MenuAction::ReturnToTitle;
    }
    return MenuAction::None;
}

MenuAction Menu::Handle(const Input& input, std::optional<SDL_FPoint> hover,
                        std::optional<SDL_FPoint> click, const MenuContext& context) {
    if (input.IsKeyPressed(SDLK_ESCAPE)) {
        if (screen != Screen::Main) Back();
        else if (pause) return MenuAction::Resume;
        return MenuAction::None;
    }

    const auto rows = Rows(context);
    const int count = static_cast<int>(rows.size());
    if (!rows[selection].enabled) ++selection;
    const auto selectAt = [&](SDL_FPoint point) -> std::optional<int> {
        for (int i = 0; i < count; ++i)
            if (rows[i].enabled && Contains(point, RowRect(i))) return i;
        return std::nullopt;
    };
    if (hover) {
        if (const auto hovered = selectAt(*hover)) selection = *hovered;
    }
    if (click) {
        if (const auto hit = selectAt(*click)) {
            selection = *hit;
            const auto box = RowRect(selection);
            return Activate(rows[selection].entry, click->x < box.x + box.w - 138 ? -1 : 1, context);
        }
    }

    const int direction = static_cast<int>(input.IsKeyPressed(SDLK_DOWN) || input.IsKeyPressed(SDLK_S)) -
                          static_cast<int>(input.IsKeyPressed(SDLK_UP) || input.IsKeyPressed(SDLK_W));
    if (direction) {
        do { selection = (selection + direction + count) % count; } while (!rows[selection].enabled);
    }
    if (rows[selection].entry == Entry::Volume) {
        if (input.IsKeyPressed(SDLK_LEFT)) return MenuAction::VolumeDown;
        if (input.IsKeyPressed(SDLK_RIGHT)) return MenuAction::VolumeUp;
    }
    if (input.IsKeyPressed(SDLK_RETURN) || input.IsKeyPressed(SDLK_KP_ENTER) || input.IsKeyPressed(SDLK_SPACE))
        return Activate(rows[selection].entry, 1, context);
    return MenuAction::None;
}

void Menu::Text(Renderer& renderer, float x, float y, std::string_view value, float size, SDL_Color tint) const {
    if (!font.Get()) {
        const std::string fallback(value);
        CampaignDraw::Text(renderer, x, y, fallback.c_str(), tint);
        return;
    }
    SDL_SetTextureColorMod(font.Get(), tint.r, tint.g, tint.b);
    SDL_SetTextureAlphaMod(font.Get(), tint.a);
    const float scale = size / 32.0f;
    for (const unsigned char letter : value) {
        if (letter < 32 || letter > 126) continue;
        const int glyph = letter - 32;
        const SDL_FRect source{static_cast<float>(glyph % 16 * 40), static_cast<float>(glyph / 16 * 48), 40, 48};
        const SDL_FRect dest{x - 4 * scale, y, 40 * scale, 48 * scale};
        if (letter != ' ') renderer.DrawTexture(font, dest, &source);
        x += MenuGlyphWidths[glyph] * scale;
    }
}

void Menu::Render(Renderer& renderer, const MenuContext& context, float clock) const {
    const bool titlePage = !pause && screen == Screen::Main;
    if (titlePage) {
        // A left-side scrim keeps the controls legible over the changing landscape.
        for (int x = 0; x < 804; x += 12) {
            const float fraction = x / 804.0f;
            const auto opacity = static_cast<Uint8>(238 * (1.0f - fraction * fraction));
            Rect(renderer, {static_cast<float>(x), 0, 12, 720}, {9, 13, 25, opacity});
        }
        if (title.Get()) {
            const SDL_FRect mark{64, 62, 578, 153};
            renderer.DrawTexture(title, mark);
        } else {
            Text(renderer, 75, 112, "SHADOW WORLD", 54, paper);
        }
        Rect(renderer, {75, 239, 318, 1}, {213, 172, 111, 133});
        Icon(renderer, 75, 239, accent);
    } else {
        Rect(renderer, {0, 0, 1280, 720}, {5, 9, 20, 155});
        Rect(renderer, {359, 124, 562, 505}, {12, 18, 34, 246});
        Rect(renderer, {359, 124, 562, 2}, {205, 166, 111, 225});
        Rect(renderer, {359, 628, 562, 1}, {128, 142, 176, 88});
        const char* heading = screen == Screen::Controls ? "Controls"
            : screen == Screen::Settings ? "Settings"
            : screen == Screen::ConfirmNew ? "Begin a new game?"
            : screen == Screen::ConfirmExit ? "Return to title?" : "Paused";
        Text(renderer, 385, 154, heading, 42, paper);
        if (screen == Screen::ConfirmNew) {
            Text(renderer, 386, 229, "Your old save is kept until the new run saves.", 18, dim);
        } else if (screen == Screen::ConfirmExit) {
            Text(renderer, 386, 229, "Unsaved progress in this chapter will be lost.", 18, dim);
        } else if (pause && screen == Screen::Main) {
            Text(renderer, 386, 227, context.training ? "Combat Trial" : "Campaign", 18, dim);
        }
    }
    if (screen == Screen::Controls) {
        constexpr const char* keys[] = {"A / D", "Space", "Shift / X", "1 - 5", "J / K", "Hold E", "Tab", "U / I", "Esc"};
        constexpr const char* tasks[] = {"Move", "Jump / double jump / wall jump", "Ground / air dash", "Choose an element", "Throw / blade", "Interact",
                                         "Open map", "Choose a checkpoint route", "Pause"};
        for (int i = 0; i < 9; ++i) {
            const float y = 228.0f + i * 32.0f;
            Text(renderer, 387, y, keys[i], 18, accent);
            Text(renderer, 564, y, tasks[i], 18, paper);
            Rect(renderer, {386, y + 29, 508, 1}, {118, 130, 158, 64});
        }
    }

    const auto rows = Rows(context);
    for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
        const auto& row = rows[i];
        const auto box = RowRect(i);
        const bool active = selection == i && row.enabled;
        const float pulse = 0.5f + 0.5f * std::sin(clock * 3.8f);
        if (active) {
            Rect(renderer, box, {47, 57, 81, 217});
            Rect(renderer, {box.x, box.y, 2, box.h}, accent);
            Rect(renderer, {box.x, box.y + box.h - 1, box.w, 1}, {214, 168, 112, 123});
            Icon(renderer, box.x + 18, box.y + box.h * 0.5f,
                 {accent.r, accent.g, accent.b, static_cast<Uint8>(167 + 88 * pulse)});
        } else {
            Rect(renderer, {box.x, box.y + box.h - 1, box.w, 1}, {111, 130, 158, 54});
        }
        const bool saved = row.entry == Entry::Continue && context.savedChapter;
        const std::string note = saved ? std::string(GetChapter(*context.savedChapter).title)
                                        : row.note ? row.note : "";
        const bool volume = row.entry == Entry::Volume;
        const bool fullscreen = row.entry == Entry::Fullscreen;
        Text(renderer, box.x + 35, box.y + (note.empty() ? 8.0f : 1.0f), row.label, 22,
             !row.enabled ? muted : active ? accent : paper);
        if (!note.empty()) Text(renderer, box.x + 35, box.y + 25, note, 13, row.enabled ? dim : muted);
        if (volume) {
            const std::string level = "<   " + std::to_string(context.musicVolume) + "%   >";
            Text(renderer, box.x + box.w - 147, box.y + 7, level, 18, paper);
        } else if (fullscreen) {
            Text(renderer, box.x + box.w - 74, box.y + 8, context.fullscreen ? "On" : "Off", 18, paper);
        }
    }
    Text(renderer, titlePage ? 75.0f : 385.0f, titlePage ? 664.0f : 657.0f,
         titlePage ? "Up / Down  Navigate     Enter  Select" : "Enter  Select     Esc  Back", 15, dim);
}
