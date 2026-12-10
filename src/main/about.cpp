// The About tab at the end of the menu (round 36): the version, who made the
// port with a link to their GitHub, and the credits (as in README.md).
#include <string>
#include <vector>

#ifdef _WIN32
#include "SDL.h"
#else
#include "SDL2/SDL.h"
#endif

#include "recompui/config.h"
#include "elements/ui_button.h"
#include "elements/ui_element.h"
#include "elements/ui_label.h"
#include "elements/ui_scroll_container.h"

#include "btx_config.h"

namespace {
    const char* const author_url = "https://github.com/wootbeer";
    const char* const project_url = "https://github.com/wootbeer/btrecomp";

    const char* const credits[] = {
        "N64Recomp and N64ModernRuntime by Mr-Wiseguy and contributors, which this port is built with",
        "RT64 by Dario and contributors, the renderer",
        "RecompFrontend by the N64Recomp contributors, the launcher and input layer",
        "n64sym by shygoo, used to name the library functions",
        "rabbitizer by Decompollaborate, the MIPS decoder used by the project's tools",
        "The CRT screen filter is based on Timothy Lottes' CRT shader, and the LCD filter on LCD3x by Gigaherz",
        "Fonts: Exo 2 (SIL Open Font License), Noto Emoji (SIL Open Font License) and PromptFont",
    };

    void open_url(const char* url) {
        if (SDL_OpenURL(url) != 0) {
            fprintf(stderr, "Couldn't open %s: %s\n", url, SDL_GetError());
        }
    }
}

void btx::config::add_about_tab(const std::string& version) {
    recompui::config::create_tab(
        "About",
        "about",
        [version](recompui::ContextId context, recompui::Element* parent) {
            using namespace recompui;

            auto* scroll = context.create_element<ScrollContainer>(parent, ScrollDirection::Vertical);
            auto* page = context.create_element<Element>(scroll);
            page->set_display(Display::Flex);
            page->set_flex_direction(FlexDirection::Column);
            page->set_padding(24, Unit::Dp);
            page->set_gap(8, Unit::Dp);

            context.create_element<Label>(page, "BattleTanx Recompiled", LabelStyle::Large);
            context.create_element<Label>(page, "Version " + version, LabelStyle::Small);

            auto* author = context.create_element<Element>(page);
            author->set_display(Display::Flex);
            author->set_flex_direction(FlexDirection::Row);
            author->set_align_items(AlignItems::Center);
            author->set_gap(16, Unit::Dp);
            author->set_margin_top(8, Unit::Dp);
            author->set_as_navigation_container(NavigationType::Horizontal);
            context.create_element<Label>(author, "By wootbeer", LabelStyle::Normal);
            auto* github = context.create_element<Button>(author, "GitHub", ButtonStyle::Primary);
            github->add_pressed_callback([]() { open_url(author_url); });
            auto* project = context.create_element<Button>(author, "Project Page", ButtonStyle::Secondary);
            project->add_pressed_callback([]() { open_url(project_url); });

            auto* heading = context.create_element<Label>(page, "Credits", LabelStyle::Normal);
            heading->set_margin_top(16, Unit::Dp);
            for (const char* line : credits) {
                context.create_element<Label>(page, line, LabelStyle::Small);
            }

            auto* note = context.create_element<Label>(page,
                "BattleTanx belongs to its owners. This is an unofficial fan project, not affiliated with them; "
                "you need your own copy of the game to play.", LabelStyle::Annotation);
            note->set_margin_top(16, Unit::Dp);
        });
}
