#pragma once

#include <SDL3/SDL.h>
#include <optional>
#include <string_view>
#include <vector>

#include "Engine/Renderer/Texture.hpp"

class Input;
class Renderer;

enum class MenuAction { None, Continue, NewGame, Training, Resume, VolumeDown, VolumeUp,
                        Fullscreen, ReturnToTitle, Quit };

struct MenuContext {
    std::optional<int> savedChapter;
    int musicVolume = 80;
    bool fullscreen = false;
    bool training = false;
};

class Menu {
public:
    void Load(Renderer& renderer);
    void Shutdown();
    void OpenTitle();
    void OpenPause();
    MenuAction Handle(const Input& input, std::optional<SDL_FPoint> hover,
                      std::optional<SDL_FPoint> click, const MenuContext& context);
    void Render(Renderer& renderer, const MenuContext& context, float clock) const;

private:
    enum class Screen { Main, Controls, Settings, ConfirmNew, ConfirmExit };
    enum class Entry { Continue, NewGame, Training, Resume, Controls, Settings, ReturnToTitle,
                       Quit, Volume, Fullscreen, Back, ConfirmNew, ConfirmExit };
    struct Row {
        Entry entry;
        const char* label;
        const char* note = nullptr;
        bool enabled = true;
    };

    std::vector<Row> Rows(const MenuContext& context) const;
    SDL_FRect RowRect(int row) const;
    void Show(Screen screen);
    void Back();
    MenuAction Activate(Entry entry, int adjustment, const MenuContext& context);
    void Text(Renderer& renderer, float x, float y, std::string_view value,
              float size, SDL_Color tint) const;

    Texture font;
    Texture title;
    Screen screen = Screen::Main;
    bool pause = false;
    int selection = 0;
    int parentSelection = 0;
};
