// This is an open source non-commercial project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java: https://pvs-studio.com
/**
 * This file is part of Special K.
 *
 * Special K is free software : you can redistribute it
 * and/or modify it under the terms of the GNU General Public License
 * as published by The Free Software Foundation, either version 3 of
 * the License, or (at your option) any later version.
 *
 * Special K is distributed in the hope that it will be useful,
 *
 * But WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Special K.
 *
 *   If not, see <http://www.gnu.org/licenses/>.
 *
**/

#include <SpecialK/stdafx.h>

#include <SpecialK/control_panel.h>
#include <SpecialK/control_panel/layout.h>
#include <SpecialK/framerate.h>

#include <imgui/font_awesome.h>

extern float __target_fps;

std::string SK_GetFriendlyAppName (void);

using namespace SK::ControlPanel;

namespace
{
  struct page_s
  {
    const char* icon;
    const char* name;
  };

  constexpr page_s page_info [(int)Page::Count] =
  {
    { ICON_FA_HOME,           "Overview"        },
    { ICON_FA_GAMEPAD,        "Game"            },
    { ICON_FA_TACHOMETER_ALT, "Framerate"       },
    { ICON_FA_IMAGE,          "Graphics"        },
    { ICON_FA_DESKTOP,        "Display & HDR"   },
    { ICON_FA_KEYBOARD,       "Input"           },
    { ICON_FA_VOLUME_UP,      "Sound"           },
    { ICON_FA_CHART_BAR,      "OSD & Widgets"   },
    { ICON_FA_CAMERA,         "Screenshots"     },
    { ICON_FA_BELL,           "Notifications"   },
    { ICON_FA_PLUG,           "Plug-Ins"        },
    { ICON_FA_USERS,          "Platform"        },
    { ICON_FA_TOOLS,          "Compatibility"   },
    { ICON_FA_PAINT_BRUSH,    "Interface"       }
  };

  const ImVec4 accent    (0.302f, 0.639f, 1.000f, 1.0f);
  const ImVec4 text_dim  (0.560f, 0.596f, 0.667f, 1.0f);
  const ImVec4 text_soft (0.765f, 0.788f, 0.835f, 1.0f);

  Page   current_page  = Page::Overview;
  bool   minimized     = false;
  char   search [128]  = { };
  bool   focus_search  = false;
  bool   focus_content = false;      // With a gamepad or the keyboard
  ImVec2 window_size   = { };        // Of the whole window
  float  content_width = 0.0f;       // That everything on the current page needs
  bool   scroll_width  = false;      // There is not enough room for that
  int    colors_pushed = 0;
  int    vars_pushed   = 0;

  void
  push_theme (void)
  {
    const auto color = [](ImGuiCol which, float r, float g, float b, float a = 1.0f)
    {
      ImGui::PushStyleColor (which, ImVec4 (r, g, b, a));
      ++colors_pushed;
    };

    const auto var = [](ImGuiStyleVar which, auto value)
    {
      ImGui::PushStyleVar (which, value);
      ++vars_pushed;
    };

    colors_pushed = 0;
    vars_pushed   = 0;

    const float window_alpha =
      config.imgui.render.disable_alpha ? 1.0f : 0.96f;

    color (ImGuiCol_Text,                  0.894f, 0.906f, 0.933f);
    color (ImGuiCol_TextDisabled,          0.500f, 0.537f, 0.608f);
    color (ImGuiCol_WindowBg,              0.075f, 0.086f, 0.110f, window_alpha);
    color (ImGuiCol_ChildBg,               0.000f, 0.000f, 0.000f, 0.0f);
    color (ImGuiCol_PopupBg,               0.086f, 0.098f, 0.129f, 0.98f);
    color (ImGuiCol_TitleBg,               0.118f, 0.137f, 0.180f);
    color (ImGuiCol_TitleBgActive,         0.141f, 0.259f, 0.416f);
    color (ImGuiCol_MenuBarBg,             0.094f, 0.106f, 0.137f);
    color (ImGuiCol_Border,                0.190f, 0.216f, 0.270f, 0.90f);
    color (ImGuiCol_FrameBg,               0.059f, 0.067f, 0.090f);
    color (ImGuiCol_FrameBgHovered,        0.110f, 0.145f, 0.208f);
    color (ImGuiCol_FrameBgActive,         0.125f, 0.184f, 0.286f);
    color (ImGuiCol_CheckMark,             0.302f, 0.639f, 1.000f);
    color (ImGuiCol_SliderGrab,            0.302f, 0.639f, 1.000f, 0.80f);
    color (ImGuiCol_SliderGrabActive,      0.450f, 0.730f, 1.000f);
    color (ImGuiCol_Button,                0.157f, 0.192f, 0.259f);
    color (ImGuiCol_ButtonHovered,         0.200f, 0.286f, 0.431f);
    color (ImGuiCol_ButtonActive,          0.235f, 0.376f, 0.600f);
    color (ImGuiCol_Header,                0.165f, 0.208f, 0.290f);
    color (ImGuiCol_HeaderHovered,         0.180f, 0.255f, 0.388f);
    color (ImGuiCol_HeaderActive,          0.200f, 0.314f, 0.502f);
    color (ImGuiCol_Separator,             0.190f, 0.216f, 0.270f);
    color (ImGuiCol_ScrollbarBg,           0.000f, 0.000f, 0.000f, 0.0f);
    color (ImGuiCol_ScrollbarGrab,         0.220f, 0.255f, 0.325f);
    color (ImGuiCol_ScrollbarGrabHovered,  0.290f, 0.340f, 0.435f);
    color (ImGuiCol_ScrollbarGrabActive,   0.350f, 0.420f, 0.545f);
    color (ImGuiCol_ResizeGrip,            0.302f, 0.639f, 1.000f, 0.20f);
    color (ImGuiCol_ResizeGripHovered,     0.302f, 0.639f, 1.000f, 0.60f);
    color (ImGuiCol_ResizeGripActive,      0.302f, 0.639f, 1.000f, 0.90f);
    color (ImGuiCol_NavHighlight,          0.302f, 0.639f, 1.000f);

    const float scale =
      ImGui::GetIO ().FontGlobalScale;

    var (ImGuiStyleVar_WindowRounding,    8.0f * scale);
    var (ImGuiStyleVar_ChildRounding,     6.0f * scale);
    var (ImGuiStyleVar_PopupRounding,     6.0f * scale);
    var (ImGuiStyleVar_FrameRounding,     5.0f * scale);
    var (ImGuiStyleVar_GrabRounding,      4.0f * scale);
    var (ImGuiStyleVar_FrameBorderSize,   1.0f);
    var (ImGuiStyleVar_WindowBorderSize,  1.0f);
    var (ImGuiStyleVar_ItemSpacing,       ImVec2 (9.0f * scale, 6.0f * scale));
    var (ImGuiStyleVar_FramePadding,      ImVec2 (7.0f * scale, 4.0f * scale));
  }

  void
  pop_theme (void)
  {
    ImGui::PopStyleVar   (vars_pushed);
    ImGui::PopStyleColor (colors_pushed);
  }

  bool
  key_pressed (bool& was_down, bool is_down)
  {
    return ! std::exchange (was_down, is_down) && is_down;
  }

  // Ctrl+F, also while the game gets the keyboard input
  bool
  search_key_pressed (void)
  {
    const auto& io =
      ImGui::GetIO ();

    static bool was_down = false;
    const  bool pressed  =
      key_pressed (was_down, io.KeyCtrl && (! io.KeyAlt) && (! io.KeyShift) && io.KeysDown ['F']);

    // It may be what the user wants to assign to something else
    return
      pressed && GImGui->OpenPopupStack.empty ();
  }

  void
  draw_search_field (float width)
  {
    const auto& style = ImGui::GetStyle    ();
    const float em  = ImGui::GetFontSize ();
    const auto  id    = ImGui::GetID ("###SK_CPL_SEARCH");

    if (auto* text = ImGui::GetInputTextState (id); focus_search && GImGui->ActiveId == id && text != nullptr)
    {
      text->SelectAll ();
      focus_search = false;
    }

    else if (std::exchange (focus_search, false))
    {
      ImGui::FocusWindow (ImGui::GetCurrentWindow ());

      // Works on any navigation layer, unlike SetKeyboardFocusHere
      GImGui->NavNextActivateId    = id;
      GImGui->NavNextActivateFlags = ImGuiActivateFlags_PreferInput;
    }

    const ImVec2 pos       = ImGui::GetCursorScreenPos ();
    const float  icon_room = em * 1.5f;
    const bool   active    = GImGui->ActiveId == id;
    const bool   filled    = *search != '\0';

    ImGui::PushStyleVar      (ImGuiStyleVar_FramePadding, ImVec2 (icon_room, style.FramePadding.y));
    ImGui::PushStyleColor    (ImGuiCol_Border, active || filled ? accent : style.Colors [ImGuiCol_Border]);
    ImGui::SetNextItemWidth  (width);
    const bool entered =
    ImGui::InputTextWithHint ( "###SK_CPL_SEARCH", "Search settings, INI keys and synonyms",
                                 search, sizeof (search), ImGuiInputTextFlags_EscapeClearsAll |
                                                          ImGuiInputTextFlags_AutoSelectAll   |
                                                          ImGuiInputTextFlags_EnterReturnsTrue );
    ImGui::PopStyleColor     ();
    ImGui::PopStyleVar       ();

    // From here to the results. The menu bar is a navigation layer of its own, that arrow keys don't leave.
    static bool was_down = false;
    const  bool     down =
      key_pressed (was_down, active && ImGui::GetIO ().KeysDown [VK_DOWN]);

    if (active && (entered || down))
    {
      ImGui::ClearActiveID ();
      focus_content = true;
    }

    else if (GImGui->NavId == id && GImGui->NavMoveDir == ImGuiDir_Down)
    {
      ImGui::NavMoveRequestCancel ();
      focus_content = true;
    }

    const ImRect rect (ImGui::GetItemRectMin (), ImGui::GetItemRectMax ());
          auto*  list = ImGui::GetWindowDrawList ();

    const float text_y =
      rect.Min.y + (rect.GetHeight () - em) * 0.5f;

    list->AddText ( ImVec2 (pos.x + em * 0.35f, text_y),
                      ImGui::GetColorU32 (active || filled ? accent : text_dim), ICON_FA_SEARCH );

    if (filled)
    {
      // On top of the field, which gets the clicks otherwise
      const ImRect button (ImVec2 (rect.Max.x - icon_room, rect.Min.y), rect.Max);

      const bool hovered =
        ImGui::IsMouseHoveringRect (button.Min, button.Max) &&
        ImGui::IsWindowHovered     (ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);

      list->AddRectFilled ( button.Min + ImVec2 (0.0f, 1.0f), button.Max - ImVec2 (1.0f, 1.0f),
                              ImGui::GetColorU32 (ImGuiCol_FrameBg) );
      list->AddText       ( ImVec2 (button.Min.x + em * 0.40f, text_y),
                              ImGui::GetColorU32 (hovered ? style.Colors [ImGuiCol_Text] : text_dim), ICON_FA_TIMES );

      if (hovered && ImGui::IsMouseClicked (ImGuiMouseButton_Left))
      {
        *search = '\0';

        // It would write back its own copy of the text
        if (active)
          ImGui::ClearActiveID ();

        focus_search = true;
      }
    }

    else if (! active)
    {
      constexpr char key [] = "Ctrl + F";

      const float key_width =
        ImGui::CalcTextSize (key).x;

      if (width > key_width + em * 20.0f)
        list->AddText (ImVec2 (rect.Max.x - key_width - em * 0.5f, text_y), ImGui::GetColorU32 (text_dim), key);
    }
  }

  void
  draw_top (const char* title, bool* open, const std::function <void (void)>& menus)
  {
    if (! ImGui::BeginMenuBar ())
      return;

    const auto& style = ImGui::GetStyle    ();
    const float em  = ImGui::GetFontSize ();

    // The part before the game's name, which has its own place at the bottom
    std::string_view name (title);
                     name = name.substr (0, name.find ("  Control Panel"));

    // Shows that the gamepad or keyboard controls this
    if (nav_usable)
    {
      ImGui::PushStyleColor (
        ImGuiCol_Text,
          (ImVec4&&)ImColor::HSV (
            (float)               (current_time % 2800)/ 2800.f,
              (.5f + (sin ((float)(current_time % 500) / 500.f)) * .5f) / 2.f,
                 1.f )
      );
    }

    const float bar_width =
      ImGui::GetWindowWidth ();

    if (bar_width > em * 48.0f)
      ImGui::TextUnformatted (name.data (), name.data () + name.size ());
    else
      ImGui::TextUnformatted ("SK");

    if (nav_usable)
      ImGui::PopStyleColor ();

    static float menus_width   = 0.0f;
    const  float buttons_width = ImGui::GetFrameHeight () * 2.0f + style.ItemSpacing.x;

    const float start = bar_width > em * 48.0f ? std::max (ImGui::GetCursorPosX (), em * 12.5f) : ImGui::GetCursorPosX ();
    const float end   = bar_width - style.WindowPadding.x - buttons_width - menus_width;

    ImGui::SetCursorPosX (start);

    draw_search_field (std::max (em * 6.0f, end - start - style.ItemSpacing.x * 2.0f));

    const float menus_start =
      ImGui::GetCursorPosX ();

    if (! config.imgui.use_mac_style_menu)
      menus ();

    menus_width =
      ImGui::GetCursorPosX () - menus_start;

    ImGui::SetCursorPosX (bar_width - style.WindowPadding.x - buttons_width);

    ImGui::PushStyleColor (ImGuiCol_Button, ImVec4 (0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor (ImGuiCol_Border, ImVec4 (0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleVar   (ImGuiStyleVar_FramePadding, ImVec2 (0.0f, style.FramePadding.y));

    const ImVec2 button_size (ImGui::GetFrameHeight (), 0.0f);

    if (ImGui::Button (minimized ? ICON_FA_WINDOW_MAXIMIZE "###SK_CPL_MINIMIZE" : ICON_FA_WINDOW_MINIMIZE "###SK_CPL_MINIMIZE", button_size))
      minimized = ! minimized;

    ImGui::SetItemTooltip (minimized ? "Show All" : "Only Show This Bar");

    if (ImGui::Button (ICON_FA_TIMES "###SK_CPL_CLOSE", button_size))
      *open = false;

    ImGui::PopStyleVar   ();
    ImGui::PopStyleColor (2);
    ImGui::EndMenuBar    ();
  }

  void
  draw_pages (float width, float height)
  {
    const float em  = ImGui::GetFontSize ();
    const bool  icons = width < em * 5.0f;
    const auto& style = ImGui::GetStyle ();

    ImGui::BeginChild ("###SK_CPL_PAGES", ImVec2 (width, height), false, ImGuiWindowFlags_NavFlattened);

    const float item_height =
      std::min ( em * 1.9f, std::max (em * 1.25f, height / (int)Page::Count - 1.0f) );

    ImGui::PushStyleVar (ImGuiStyleVar_ItemSpacing, ImVec2 (0.0f, 1.0f));

    for (int i = 0; i < (int)Page::Count; ++i)
    {
      const auto page = (Page)i;

      if (page != Page::Overview && ! Search::HasContent (page))
        continue;

      const bool searching = *search != '\0' && Search::CountMatches () > 0;
      const int  matches   = Search::CountMatches (page);
      const bool selected  = *search == '\0' && page == current_page;
      const bool nothing   = *search != '\0' && matches == 0;

      const ImVec2 pos =
        ImGui::GetCursorScreenPos ();

      ImGui::PushID         (i);
      ImGui::PushStyleColor (ImGuiCol_Header, ImVec4 (0.141f, 0.259f, 0.416f, 1.0f));

      if (ImGui::Selectable ("###SK_CPL_PAGE", selected, 0, ImVec2 (ImGui::GetContentRegionAvail ().x, item_height)))
      {
        if (searching && matches > 0)
          Search::ScrollTo (page);

        else
        {
          current_page  = page;
          content_width = 0.0f;
          *search       = '\0';
        }
      }

      ImGui::PopStyleColor ();

      if (icons)
        ImGui::SetItemTooltip ("%s", page_info [i].name);

      ImGui::PopID ();

      auto*       list   = ImGui::GetWindowDrawList ();
      const float text_y = pos.y + (item_height - em) * 0.5f;
      const float right  = pos.x + ImGui::GetContentRegionMax ().x;

      const ImU32 icon_color = ImGui::GetColorU32 (nothing ? ImVec4 (0.30f, 0.33f, 0.39f, 1.0f) : selected || matches > 0 ? accent : text_dim);
      const ImU32 text_color = ImGui::GetColorU32 (nothing ? ImVec4 (0.36f, 0.39f, 0.45f, 1.0f) : selected || matches > 0 ? style.Colors [ImGuiCol_Text] : text_soft);

      const float icon_width =
        ImGui::CalcTextSize (page_info [i].icon).x;

      list->AddText (ImVec2 (pos.x + em * 1.1f - icon_width * 0.5f, text_y), icon_color, page_info [i].icon);

      if (! icons)
        list->AddText (ImVec2 (pos.x + em * 2.3f, text_y), text_color, page_info [i].name);

      if (matches > 0)
      {
        const std::string count = std::to_string (matches);
        const ImVec2      room  = ImGui::CalcTextSize (count.c_str ());
        const float       pad   = em * 0.40f;

        if (icons)
          list->AddCircleFilled (ImVec2 (right - em * 0.25f, pos.y + em * 0.4f), em * 0.2f, ImGui::GetColorU32 (accent));

        else
        {
          const ImVec2 min (right - room.x - pad * 2.0f - em * 0.4f, text_y - 1.0f);
          const ImVec2 max (right - em * 0.4f,                       text_y + em + 1.0f);

          list->AddRectFilled (min, max, ImGui::GetColorU32 (ImVec4 (0.302f, 0.639f, 1.0f, 0.25f)), em * 0.5f);
          list->AddText       (ImVec2 (min.x + pad, text_y), ImGui::GetColorU32 (ImVec4 (0.70f, 0.85f, 1.0f, 1.0f)), count.c_str ());
        }
      }
    }

    ImGui::PopStyleVar ();
    ImGui::EndChild    ();
  }

  void
  draw_bottom (void)
  {
    const char* hovered =
      Search::GetHoveredName ();

    ImGui::PushStyleColor (ImGuiCol_Text, text_dim);

    std::string right =
      SK_GetFriendlyAppName ();

    if (config.platform.show_playtime)
    {
      __time64_t now = 0ULL;
        _time64 (&now);

      const auto elapsed =
        sk::narrow_cast <uint32_t> (now - __SK_DLL_AttachTime);

      right += std::format ("     {}:{:02}:{:02}", elapsed / 3600, (elapsed / 60) % 60, elapsed % 60);
    }

    const float width      = ImGui::GetContentRegionAvail ().x;
    const float right_size = ImGui::CalcTextSize (right.c_str ()).x + ImGui::GetFontSize ();

    if (*hovered != '\0')
    {
      ImGui::PushStyleColor  (ImGuiCol_Text, text_soft);
      ImGui::TextUnformatted (hovered);
      ImGui::PopStyleColor   ();
    }

    else if (*search != '\0')
      ImGui::TextUnformatted ("Esc clears the search");
    else
      ImGui::TextUnformatted ("Point at a setting to see its name in the INI file");

    if (ImGui::GetItemRectSize ().x + right_size < width)
    {
      ImGui::SameLine        (ImGui::GetStyle ().WindowPadding.x + width - right_size + ImGui::GetFontSize () * 0.5f);
      ImGui::TextUnformatted (right.c_str ());
    }

    ImGui::PopStyleColor ();
  }

  void
  draw_result_count (void)
  {
    const int count =
      Search::CountMatches ();

    // None of this is part of the results
    auto* filtered =
      std::exchange (SK_ImGui_Filter.Window, nullptr);

    if (count == 0)
    {
      ImGui::Text            ( Search::CountINIOnly () > 0 ? "Nothing in this panel matches \"%s\"" :
                                                           "Nothing found for \"%s\"", search );
      ImGui::PushStyleColor  (ImGuiCol_Text, text_dim);
      ImGui::TextUnformatted ("Try fewer or shorter words, or part of a name. Settings for other render APIs or stores are not shown.");
      ImGui::PopStyleColor   ();

      if (ImGui::Button ("Clear Search"))
        *search = '\0';
    }

    else
    {
      ImGui::Text           (count == 1 ? "%d setting" : "%d settings", count);
      ImGui::SameLine       ();
      ImGui::PushStyleColor (ImGuiCol_Text, text_dim);
      ImGui::Text           (count == 1 ? "matches \"%s\"" : "match \"%s\"", search);
      ImGui::PopStyleColor  ();
    }

    SK_ImGui_Filter.Window = filtered;
    SK_ImGui_LayoutMoved ();
  }
}

const char*
SK::ControlPanel::Layout::GetPageName (Page page)
{
  return page_info [(int)page].name;
}

void
SK::ControlPanel::Layout::Begin (const char* title, bool* open, const std::function <void (void)>& menus)
{
  auto& io =
    ImGui::GetIO ();

  push_theme ();

  const float  em = ImGui::GetFontSize ();
  const ImVec2 most ( 0.95f * io.DisplaySize.x, 0.92f * io.DisplaySize.y );
  const ImVec2 least ( std::min (em * 24.0f, most.x), std::min (em * 14.0f, most.y) );

  // Again after the resolution or scale changes
  static ImVec2 last_display = { };
  static float  last_font    = 0.0f;

  const bool other_display =
    last_display.x != io.DisplaySize.x || last_display.y != io.DisplaySize.y;

  const bool reset =
    other_display || last_font != em;

  last_display = io.DisplaySize;
  last_font    = em;

  if (reset)
  {
    window_size = ImVec2 ( std::min (most.x, em * 62.0f),
                    std::min (most.y, em * 46.0f) );
    content_width = 0.0f;
  }

  const ImVec2 top_padding (em * 0.5f, em * 0.55f);
  const float  top_height = em + top_padding.y * 2.0f;

  const bool narrow      = window_size.x < em * 44.0f;
  const float pages_width = narrow ? em * 2.6f : em * 11.5f;

  // Wide content is not cut off as long as there is room
  if (content_width > 0.0f && ! minimized && *search == '\0')
  {
    const float needed =
      std::min (most.x, content_width + pages_width + em * 2.5f);

    if (needed > window_size.x + 1.0f)
    {
      window_size.x = needed;
      ImGui::SetNextWindowSize (window_size, ImGuiCond_Always);
    }
  }

  // Not out of the picture on the right or at the bottom. For another resolution, it is centered anyway.
  if ( const auto* window = ImGui::FindWindowByName (title);
                   window != nullptr && window->Size.x < window_size.x && (! minimized) && (! other_display) )
  {
    ImGui::SetNextWindowPos (
      ImVec2 ( std::max (0.0f, std::min (window->Pos.x, io.DisplaySize.x - window_size.x - em)),
               std::max (0.0f, std::min (window->Pos.y, io.DisplaySize.y - window_size.y - em)) ), ImGuiCond_Always
    );
  }

  static bool was_minimized = false;

  if (reset || was_minimized != minimized || minimized)
    ImGui::SetNextWindowSize (minimized ? ImVec2 (std::min (window_size.x, em * 48.0f), top_height + 2.0f) : window_size, ImGuiCond_Always);

  was_minimized = minimized;

  ImGui::SetNextWindowSizeConstraints (minimized ? ImVec2 (0.0f, 0.0f) : least, most);

  ImGui::PushStyleVar (ImGuiStyleVar_WindowPadding, ImVec2 (em * 0.6f, em * 0.5f));
  ImGui::PushStyleVar (ImGuiStyleVar_FramePadding,  top_padding);

  ImGui::Begin (
    title, open,
      ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoCollapse  |
      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse                     |
      ( minimized ? ImGuiWindowFlags_NoResize : 0 )
  );

  // Bright parts of a HDR picture shine through, nothing is fully opaque there
  if (SK_GetCurrentRenderBackend ().isHDRActive ())
  {
    const ImVec2 pos = ImGui::GetWindowPos ();

    ImGui::GetWindowDrawList ()->PushClipRectFullScreen ();

    for (int i = 0; i < 2; ++i)
      ImGui::GetWindowDrawList ()->AddRectFilled ( pos, pos + ImGui::GetWindowSize (),
                                                     ImGui::GetColorU32 (ImGuiCol_WindowBg), ImGui::GetStyle ().WindowRounding );

    ImGui::GetWindowDrawList ()->PopClipRect ();
  }

  if (! minimized)
    window_size = ImGui::GetWindowSize ();

  // When navigating by keyboard, releasing Ctrl goes to another layer, which takes the focus away again
  static int refocus = 0;

  if (search_key_pressed ())
  {
    focus_search = true;
    minimized    = false;
    refocus      = nav_usable ? 3 : 0;
  }

  else if (refocus > 0 && (! io.KeyCtrl) && --refocus == 0)
    focus_search = true;

  draw_top (title, open, menus);

  ImGui::PopStyleVar (); // FramePadding

  const auto& style =
    ImGui::GetStyle ();

  const float bottom_height = ImGui::GetTextLineHeight () + style.ItemSpacing.y * 2.0f;
  const float height        = std::max (1.0f, ImGui::GetContentRegionAvail ().y - bottom_height);

  if (! minimized)
  {
    draw_pages (pages_width, height);

    ImGui::SameLine ();
  }

  ImGui::BeginChild ( "###SK_CPL_CONTENT", minimized ? ImVec2 (1.0f, 1.0f) : ImVec2 (0.0f, height), false,
                        ImGuiWindowFlags_NavFlattened | ImGuiWindowFlags_AlwaysUseWindowPadding |
                        ( scroll_width ? ImGuiWindowFlags_HorizontalScrollbar : 0 ) );

  ImGui::PopStyleVar (); // WindowPadding

  auto* content =
    ImGui::GetCurrentWindow ();

  if (std::exchange (focus_content, false) && nav_usable)
  {
    ImGui::FocusWindow   (content);
    GImGui->NavLayer = ImGuiNavLayer_Main;
    ImGui::NavInitWindow (content, true);
  }

  // All sections were made for windows that adapt to their content, where controls have this width instead of 65% of the window
  content->ItemWidthDefault = IM_TRUNC (em * 16.0f);
  content->DC.ItemWidth     = content->ItemWidthDefault;

  // Back to the top on another page, and for other results
  static Page        last_page = Page::Overview;
  static std::string last_search;

  if (last_page != current_page || last_search != search)
  {
    if (last_search.empty () != (*search == '\0') || last_page != current_page || *search != '\0')
      ImGui::SetScrollY (0.0f);

    last_page    = current_page;
    last_search  = search;
    scroll_width = false;
  }

  // With a horizontal scrollbar, what is as wide as the window would keep it from getting smaller again
  static float last_width = 0.0f;

  if (std::exchange (last_width, window_size.x) != window_size.x)
    scroll_width = false;

  if (current_page != Page::Overview && ! Search::HasContent (current_page))
    current_page = Page::Overview;

  Search::Begin (content, minimized ? Page::Count : current_page, minimized ? "" : search);

  if (Search::IsActive () && ! minimized)
    draw_result_count ();
}

void
SK::ControlPanel::Layout::End (void)
{
  if (! minimized)
    Search::DrawINIOnly ();

  Search::End ();

  const auto* window =
    ImGui::GetCurrentWindow ();

  if (! minimized && ! scroll_width && ! window->Appearing)
  {
    content_width = window->ContentSizeIdeal.x;
    scroll_width  = content_width > window->WorkRect.GetWidth () + 1.0f &&
      (*search != '\0' || window_size.x + 1.0f >= 0.95f * ImGui::GetIO ().DisplaySize.x);
  }

  ImGui::EndChild ();

  if (! minimized)
  {
    ImGui::Separator ();
    draw_bottom      ();
  }

  pop_theme ();
}

void
SK::ControlPanel::Layout::DrawStatus (void)
{
  if (Search::IsActive () || current_page != Page::Overview || minimized)
    return;

  SK_ImGui_Filter.Nested++;

  auto& io = ImGui::GetIO ();
  auto& rb = SK_GetCurrentRenderBackend ();

  const float  em    = ImGui::GetFontSize ();
  const auto&  style   = ImGui::GetStyle    ();
  const float  width   = ImGui::GetContentRegionAvail ().x;
  const int    columns = width > em * 40.0f ? 4 : width > em * 20.0f ? 2 : 1;
  const ImVec2 tile    ((width - style.ItemSpacing.x * (columns - 1)) / columns, em * 4.3f);

  int number = 0;

  const auto draw_tile = [&](const char* caption, const std::string& value, const std::string& details)
  {
    if (number++ % columns != 0)
      ImGui::SameLine ();

    const ImVec2 min = ImGui::GetCursorScreenPos ();
    const ImVec2 max = min + tile;

    auto* list =
      ImGui::GetWindowDrawList ();

    list->AddRectFilled (min, max, ImGui::GetColorU32 (ImVec4 (0.106f, 0.122f, 0.157f, 0.9f)), style.ChildRounding);
    list->AddRect       (min, max, ImGui::GetColorU32 (ImGuiCol_Border),                       style.ChildRounding);
    list->PushClipRect  (min, max, true);

    const float x = min.x + em * 0.7f;

    list->AddText (ImGui::GetFont (), em * 0.80f, ImVec2 (x, min.y + em * 0.50f), ImGui::GetColorU32 (text_dim),     caption);
    list->AddText (ImGui::GetFont (), em * 1.25f, ImVec2 (x, min.y + em * 1.45f), ImGui::GetColorU32 (ImGuiCol_Text), value.c_str ());
    list->AddText (ImGui::GetFont (), em * 0.90f, ImVec2 (x, min.y + em * 2.95f), ImGui::GetColorU32 (text_soft),     details.c_str ());

    list->PopClipRect ();

    ImGui::Dummy (tile);
  };

  double frame_time = 0.0;

  if ( auto* limiter = SK::Framerate::GetLimiter (rb.swapchain.p, false);
             limiter != nullptr )
  {
    limiter->frame_history_snapshots->frame_history.calcMean ();
    frame_time =
      limiter->frame_history_snapshots->cached_mean.val;
  }

  draw_tile ( "FRAMERATE", frame_time > 0.0 ? std::format ("{:.1f} FPS", 1000.0 / frame_time) : std::string ("..."),
                           std::format ("{:.2f} ms", frame_time) + ( __target_fps > 0.0f ? std::format ("   Limit: {:g}", __target_fps)
                                                                                         : std::string ("   No limit") ) );

  const auto translated =
    config.apis.translated;

  draw_tile ( "RENDER API", SK_WideCharToUTF8 (translated != SK_RenderAPI::None ? SK_Render_GetAPIName (translated) : rb.name),
                            std::format ("{}-bit", static_cast <int> (SK_GetBitness ())) );

  draw_tile ( "RESOLUTION", std::format ("{} x {}", (int)io.DisplayFramebufferScale.x, (int)io.DisplayFramebufferScale.y),
                            std::format ("{:.2f} Hz   {}", rb.getActiveRefreshRate (), rb.isTrueFullscreen () ? "Fullscreen" : "Window") );

  auto& display =
    rb.displays [rb.active_display];

  const float vblank_hz =
    display.statistics.vblank_counter.getVBlankHz (SK_QueryPerf ().QuadPart);

  draw_tile ( "DISPLAY", rb.isHDRCapable () && rb.isHDRActive () ? "HDR" : "SDR",
                         vblank_hz > 0.0f ? std::format ("{:.1f} Hz   {}", vblank_hz, display.vrr.type) : std::string (rb.isHDRCapable () ? "HDR is off" : "") );

  ImGui::Spacing ();

  SK_ImGui_Filter.Nested--;
}
