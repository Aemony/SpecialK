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
#include <SpecialK/command.h>
#include <SpecialK/parameter.h>

#include <SpecialK/control_panel.h>
#include <SpecialK/control_panel/search.h>
#include <SpecialK/control_panel/layout.h>

#include <imgui/font_awesome.h>

#include <unordered_map>
#include <unordered_set>

// =====================================================================================================================
//
//  Synonyms
//
//    Searching for any of the names on the left also finds everything with one of the names on the left, or with one
//      of the related words on the right. It does not work the other way round: "buffer count" doesn't find the rest.
//
// =====================================================================================================================

static constexpr struct { const char* names; const char* related; } SK_Search_Synonyms [] =
{
  { "swapchain, swap chain, back buffer, backbuffer",     "flip model, flip discard, buffer count, presentation interval, vsync, tearing, device latency, drop late frames, mailbox" },
  { "vsync, vertical sync, present interval, presentation interval, sync interval", "tearing, latent sync, adaptive vsync, mailbox" },
  { "tearing, screen tearing, tearline",                  "vsync, latent sync, presentation interval" },
  { "fps, framerate, frame rate, frames per second",      "frame pacing, framepacing, limiter" },
  { "limiter, fps limit, fps cap, frame cap, framerate cap", "framerate limit, target fps, latent sync" },
  { "stutter, frame pacing, framepacing, frametime",      "framerate limit, sleepless, timers, busy wait" },
  { "vrr, variable refresh, gsync, g sync, freesync, adaptive sync", "auto vrr, clamp presentation interval, low latency" },
  { "latency, input lag, lag",                            "reflex, device latency, render queue, latent sync, drop late frames" },
  { "reflex, nvidia reflex",                              "latency markers, low latency, trigger point" },
  { "frame generation, framegen, dlss g, dlssg, dlss 3, dlss 4", "flip metering, frame generation pacing, menu framerate limit" },
  { "dlss, upscaling, upscaler, super resolution, ngx",   "dlaa, sharpening, preset, dynamic resolution, ray reconstruction" },
  { "hdr, high dynamic range",                            "luminance, nits, scrgb, hdr10, sdr white" },
  { "brightness",                                         "luminance, nits, sdr white" },
  { "monitor, display, screen",                           "resolution, refresh rate, bits per" },
  { "resolution",                                         "aspect ratio, dpi" },
  { "fullscreen, full screen, borderless, windowed",      "window mode, always on top, fake fullscreen, exclusive" },
  { "alt tab, background, multitasking",                  "continue rendering, always on top, focus" },
  { "controller, gamepad, joystick, pad",                 "xinput, dualsense, dualshock, playstation, xbox, rumble, deadzone, analog stick, haptic, trigger" },
  { "playstation, sony, ps4, ps5",                        "dualsense, dualshock, touchpad" },
  { "rumble, vibration, haptics, force feedback",         "haptic, vibrate, impulse" },
  { "keyboard, keys",                                     "windows key, alt tab, keybind" },
  { "keybind, key binding, hotkey, shortcut",             "toggle, button mapping" },
  { "mouse, cursor, pointer",                             "cursor boundaries, hardware cursor" },
  { "led, light bar, lightbar, rgb",                      "rgb lighting, led brightness" },
  { "sound, audio, volume",                               "mute, volume mixer, audio device" },
  { "osd, hud, overlay, on screen display",               "display osd, show osd, osd scale, widgets, hud free" },
  { "font size, text size, ui scale, ui size, scaling",   "ui scaling factor, osd scale, dpi" },
  { "monitoring, statistics, stats",                      "gpu stats, cpu stats, memory stats, disk stats, widgets" },
  { "gpu, graphics card, video card",                     "vram, gpu stats" },
  { "vram, video memory, graphics memory",                "texture cache, maximum cache size" },
  { "cpu, processor, cores",                              "reduce cpus, render priority, busy wait" },
  { "texture, textures",                                  "mipmap, anisotropic, lod bias, texture cache" },
  { "anisotropic, anisotropy, af, texture quality",       "anistropic, lod bias" },
  { "lod, level of detail",                               "lod bias" },
  { "mods, modding",                                      "mod tools, texture modding, plug in, reshade" },
  { "screenshot, screen capture, photo, picture",         "clipboard, jpeg xl, avif, png quality, snip" },
  { "recording, streaming, obs, video capture",           "osd in video capture" },
  { "notification, toast, message",                       "silent mode, popup" },
  { "achievement, trophy",                                "enhanced popup, unlock" },
  { "steam, valve",                                       "steamapi, steam overlay" },
  { "power saving, energy, battery, power",               "busy wait, mwaitx, low battery, energy efficiency" },
  { "crash, crashes, error",                              "crash handler, minidump, debug" },
  { "log, logging, logs",                                 "log level, trace, debug output" },
  { "directx, direct3d, d3d, render api, graphics api",   "vulkan, opengl, render backends" },
  { "transparency, alpha, opacity",                       "disable transparency" },
  { "screensaver, screen saver",                          "gamepad blocks screensaver" },
};

// Words for single items whose label says too little, by their label. If the label has a ###, only what follows counts.
//   The note is shown above the item in search results, for what is behind a right-click.
static constexpr struct { const char* label; const char* words; const char* note; } SK_Search_Items [] =
{
  { "###FPS_TargetOrLimit",        "framerate limit fps cap; vsync tearing mode latent sync scan mode refresh rate factors vrr bias render queue latency mode black frame insertion skip frames visualize tearlines",
                                   "VSYNC, tearing, Latent Sync and refresh rate factors: right-click the framerate limit" },
  { "###Background_FPS",           "background framerate limit refresh rate factors", nullptr },
  { "###Graph_Method",             "graph measurement timing method frame pace submit start", nullptr },
  { "###Render Thread Priority",   "render thread priority scheduling", nullptr },
  { "###SPOOF_CPU_COUNT",          "reduce cpus number of cores threads", nullptr },
  { "Auto VRR Mode",               "enable by default reapply if refresh rate changes ultra low latency",
                                   "Auto VRR behavior (defaults, re-applying, ultra low-latency): right-click Auto VRR Mode" },
  { "Clamp Presentation Interval", "vrr sync interval clamp", nullptr },
  { "Presentation Interval",       "vsync v-sync", nullptr },
  { "Enable Tearing",              "vsync off allow tearing", nullptr },
  { "SwapChain Management",        "latency", nullptr },
  { "Audio Management",            "sound volume", nullptr },
  { "###IMGUI_SCALE",              "ui scaling factor font size text", nullptr },
  { "###SecondsBeforeHidingCursor","auto hide mouse cursor idle", nullptr },
  { "###AltTabPace",               "adhd pacing alt tab", nullptr },
  { "###XInput_Deadzone",          "deadzone dead zone analog stick xbox mode", nullptr },
  { "###PS_RGB",                   "rgb lighting led light bar color", nullptr },
  { "###PlayStation_RGB",          "rgb lighting led light bar color", nullptr },
  { "###Screensaver_Behavior",     "screensaver behavior", nullptr },
  { "##Show Startup Banner",       "startup banner seconds duration", nullptr },
  { "###AchievementSound",         "achievement sound play", nullptr },
  { "###VirtualAspectRatio",       "aspect ratio stretch virtual", nullptr },
  { "###SDR_WHITE_SLIDER",         "sdr white level brightness nits", nullptr },
  { "Celsius",                     "temperature unit", nullptr },
  { "Fahrenheit",                  "temperature unit", nullptr },
};


SK_ImGui_ItemFilter SK_ImGui_Filter = { };

using SK::ControlPanel::Page;

namespace
{
  // Text in lower case with a space before every word, and without any
  struct words_s
  {
    std::string spaced;
    std::string compact;

    // Labels and names split into words where the case changes, but what the user types doesn't
    void add (std::string_view text, bool split_case = true)
    {
      char prev  = '\0';
      bool fresh = true;

      for (size_t i = 0; i < text.size (); ++i)
      {
        const char  c     = text [i];
        const bool  upper = c >= 'A' && c <= 'Z';
        const bool  lower = c >= 'a' && c <= 'z';
        const bool  digit = c >= '0' && c <= '9';

        if (! (upper || lower || digit))
        {
          // V-Sync, but not "Low Latency"
          fresh = true;
          prev  = '\0';
          continue;
        }

        if (split_case && upper && prev != '\0')
        {
          const bool next_lower =
            i + 1 < text.size () && text [i + 1] >= 'a' && text [i + 1] <= 'z';

          if ((prev >= 'a' && prev <= 'z') || (next_lower && prev >= 'A' && prev <= 'Z'))
            fresh = true;
        }

        if (std::exchange (fresh, false))
          spaced += ' ';

        const char l = upper ? sk::narrow_cast <char> (c + ('a' - 'A')) : c;

        spaced  += l;
        compact += l;
        prev     = c;
      }

      compact += '|';
    }

    bool empty (void) const { return spaced.empty (); }
  };

  std::string
  compact_of (std::string_view text)
  {
    std::string out;

    for (const char c : text)
    {
      if      (c >= 'A' && c <= 'Z')                             out += sk::narrow_cast <char> (c + ('a' - 'A'));
      else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) out += c;
    }

    return out;
  }

  std::vector <std::string>
  split_list (const char* list)
  {
    std::vector <std::string> out;
    std::string_view          rest (list);

    while (! rest.empty ())
    {
      const size_t comma = rest.find (',');

      out.emplace_back (rest.substr (0, comma));
      rest = comma == rest.npos ? std::string_view () : rest.substr (comma + 1);
    }

    return out;
  }

  struct needle_s
  {
    std::string spaced;
    std::string compact;

    explicit needle_s (std::string_view text)
    {
      words_s words;
              words.add (text, false);

      spaced  = words.spaced;
      compact = compact_of (text);
    }

    // At the start of a word, or anywhere if it's long enough not to be there by chance
    bool matches (const words_s& words) const
    {
      if (compact.empty ())
        return false;

      return words.spaced.find (spaced) != std::string::npos ||
            (compact.size () >= 4 && words.compact.find (compact) != std::string::npos);
    }
  };

  // One word of the search, or several that have a meaning together. Any of the needles will do.
  using term_s = std::vector <needle_s>;

  struct query_s
  {
    std::string            text;
    std::vector <term_s>   terms;
    std::vector <std::string>
                           typed;  // For highlighting

    uint32_t all (void) const { return terms.size () >= 32 ? ~0U : (1U << terms.size ()) - 1U; }

    uint32_t match (const words_s& words) const
    {
      uint32_t mask = 0;

      for (size_t i = 0; i < terms.size () && i < 32; ++i)
      {
        for (const auto& needle : terms [i])
        {
          if (needle.matches (words))
          {
            mask |= (1U << i);
            break;
          }
        }
      }

      return mask;
    }

    void parse (const char* query)
    {
      struct concept_s {
        std::vector <std::string> names;
        std::vector <std::string> keys;    // The same without spaces
        std::vector <std::string> related;
      };

      static const auto concepts = []
      {
        std::vector <concept_s> out;

        for (const auto& synonym : SK_Search_Synonyms)
        {
          concept_s c = { split_list (synonym.names), { }, split_list (synonym.related) };

          for (const auto& name : c.names)
            c.keys.push_back (compact_of (name));

          out.push_back (std::move (c));
        }

        return out;
      }();

      text = query;
      terms.clear ();
      typed.clear ();

      std::vector <std::string> tokens;
      words_s                   words;
                                words.add (text, false);

      std::istringstream stream (words.spaced);
      for (std::string token; stream >> token; ) tokens.push_back (token);

      typed = tokens;

      for (size_t i = 0; i < tokens.size () && terms.size () < 32; )
      {
        size_t used = 1;
        term_s term;

        for (size_t count = std::min <size_t> (3, tokens.size () - i); count > 0 && term.empty (); --count)
        {
          std::string joined, spaced;

          for (size_t n = i; n < i + count; ++n)
          {
            joined += tokens [n];
            spaced += tokens [n] + ' ';
          }

          // The last word may not be complete yet
          const bool partial =
            i + count == tokens.size () && joined.size () >= 4;

          for (const auto& c : concepts)
          {
            const bool found =
              std::any_of ( c.keys.begin (), c.keys.end (),
                [&](const std::string& key) { return key == joined || (partial && key.starts_with (joined)); } );

            if (! found)
              continue;

            if (term.empty ())
              term.emplace_back (spaced);

            for (const auto& name    : c.names)   term.emplace_back (name);
            for (const auto& related : c.related) term.emplace_back (related);

            used = count;
          }
        }

        if (term.empty ())
          term.emplace_back (tokens [i]);

        terms.push_back (std::move (term));

        i += used;
      }
    }
  };

  enum class kind_e : uint8_t { Section, Item, Text };

  struct entry_s
  {
    ImGuiID     id        = 0;
    kind_e      kind      = kind_e::Item;
    int         section   = -1;     // Index of the one that it is in
    int         row       = 0;      // Items with the same number are next to each other
    Page        page      = Page::Overview;
    const char* note      = nullptr;
    words_s     words;

    // Results of the current search
    uint32_t    mask      = 0;
    bool        shown     = false;
    bool        whole     = false;  // Section: Everything in it is shown
    bool        opens     = false;  // Section: Something in it matches
    int         matches   = 0;
    int         total     = 0;
  };

  struct index_s
  {
    std::vector        <entry_s>       entries;
    std::unordered_map <ImGuiID, int>  lookup;
    std::unordered_set <const void*>   values;

    const entry_s* find (ImGuiID id) const
    {
      const auto it =
        lookup.find (id);

      return it != lookup.cend () ? &entries [it->second] : nullptr;
    }
  };

  // Where the next item goes
  struct layout_s
  {
    float  cursor_y                   = 0.0f;
    ImVec2 cursor_pos_prev_line       = { };
    ImVec2 prev_line_size             = { };
    float  prev_line_text_base_offset = 0.0f;
  };

  struct group_s
  {
    layout_s          good;                 // After the last item that was drawn
    bool              row_shown  = false;   // Something in this row was drawn
    bool              any_shown  = false;
    bool              joined     = false;   // SameLine was called
    int               row        = 0;
    size_t            row_number = 0;
    std::vector <int> rows;
    std::vector <int> rows_beside;          // Rows of the group to the left of this one
    std::vector <int> rows_last;            // Rows of the group that ended last, in this row
  };

  struct section_s
  {
    ImGuiID id         = 0;
    int     index      = -1;     // In the index that is being made
    int     depth      = 0;
    int     body_depth = -1;     // Unknown until there is an item in it
    bool    empty      = true;
    bool    framed     = false;
    bool    heading    = false;
    bool    hide       = false;
    bool    whole      = false;
    bool    opens      = false;
  };

  enum class mode_e { Show, Hide, Filter };

  struct state_s
  {
    query_s                 query;
    bool                    active        = false;
    Page                    current       = Page::Overview;
    Page                    page          = Page::Overview;
    bool                    page_shown    = false;
    bool                    keep_running  = false;

    index_s                 index;
    index_s                 recording;
    int                     passes        = 0;       // Frames until the index is complete
    DWORD                   last_pass     = 0;
    bool                    outdated      = false;
    std::unordered_set <ImGuiID>
                            unknown;                 // Items that are not in the index, for which it was made again
    ImGuiStorage            open_sections;           // While searching, so that the user's own are kept
    ImGuiStorage*           open_backup   = nullptr;
    int                     row           = 0;
    int                     last_entry    = -1;

    std::vector <group_s>   groups;
    std::vector <section_s> sections;
    ImGuiID                 last_id       = 0;       // Of the last item that isn't text
    int                     texts         = 0;       // Since that one

    bool                    in_tooltip    = false;
    layout_s                tooltip_layout;
    ImVec2                  tooltip_cursor;
    int                     in_child      = 0;
    const void*             next_value    = nullptr;
    std::string             next_details;

    bool                    has_content [(int)Page::Count] = { };
    int                     matches     [(int)Page::Count] = { };
    float                   page_top    [(int)Page::Count] = { };
    bool                    titled      [(int)Page::Count] = { };
    int                     scroll_to     = -1;

    struct {
      ImGuiID id  = 0;
      float   top = 0.0f;
    }                       card;
    std::unordered_map <ImGuiID, float>
                            card_heights;

    const void*             hovered       = nullptr;
    const void*             last_hovered  = nullptr;
    std::string             hovered_name;

    std::unordered_map <const void*, std::string>
                            console_names;
    std::vector <std::pair <const void*, sk::iParameter *>>
                            ini_only;

    ImVec4                  header_colors [3] = { };
  };

  state_s&
  state (void)
  {
    static state_s s;
    return         s;
  }

  ImGuiWindow*
  window (void)
  {
    return SK_ImGui_Filter.Window;
  }

  // While a page is shown as it is, there's nothing to keep track of
  bool
  is_plain (const state_s& s)
  {
    return ! s.active && s.page_shown;
  }

  mode_e
  mode (const state_s& s)
  {
    if (! s.active)
      return s.page_shown ? mode_e::Show : mode_e::Hide;

    if (s.sections.empty ())
      return mode_e::Filter;

    return s.sections.back ().hide  ? mode_e::Hide :
           s.sections.back ().whole ? mode_e::Show : mode_e::Filter;
  }

  void
  save_layout (layout_s& to)
  {
    const auto& dc = window ()->DC;

    to = { dc.CursorPos.y, dc.CursorPosPrevLine, dc.PrevLineSize, dc.PrevLineTextBaseOffset };
  }

  // To the start of the line after the last item that was drawn, as if nothing had come after it
  void
  restore_layout (const layout_s& from)
  {
    auto* w  = window ();
    auto& dc = w->DC;

    dc.CursorPos.x            = IM_TRUNC (w->Pos.x + dc.Indent.x + dc.ColumnsOffset.x);
    dc.CursorPos.y            = from.cursor_y;
    dc.CursorPosPrevLine      = from.cursor_pos_prev_line;
    dc.PrevLineSize           = from.prev_line_size;
    dc.PrevLineTextBaseOffset = from.prev_line_text_base_offset;
    dc.CurrLineSize           = ImVec2 (0.0f, 0.0f);
    dc.CurrLineTextBaseOffset = 0.0f;
    dc.IsSameLine             = false;
    dc.IsSetPos               = false;
  }

  // What the caller asks about the last item has to be false
  void
  clear_last_item (void)
  {
    auto& g = *GImGui;

    g.LastItemData             = ImGuiLastItemData ();
    g.LastItemData.Rect        = ImRect (window ()->DC.CursorPos, window ()->DC.CursorPos);
    g.NextItemData.ClearFlags ();
  }

  int
  next_row (state_s& s, group_s& group)
  {
    const size_t n =
      group.row_number++;

    const int row =
      n < group.rows_beside.size () ? group.rows_beside [n] : ++s.row;

    group.rows.push_back (row);

    return row;
  }

  // Call this for everything that has a place in the layout
  void
  place_item (state_s& s, bool shown)
  {
    auto& group =
      s.groups.back ();

    if (! std::exchange (group.joined, false))
    {
      group.row       = next_row (s, group);
      group.row_shown = false;
      group.rows_last.clear ();
    }

    group.row_shown |= shown;
    group.any_shown |= shown;
  }

  bool
  hide_item (state_s& s)
  {
    restore_layout (s.groups.back ().good);
    clear_last_item ();

    return true;
  }

  // Sections have no end of their own, see where the next item is
  void
  leave_sections (state_s& s, bool framed = false, bool heading = false)
  {
    const int  depth  = window ()->DC.TreeDepth;
    const bool joined = s.groups.back ().joined;

    while (! s.sections.empty ())
    {
      auto& top = s.sections.back ();

      // Some call TreePop right after TreeNode, so that what is in it is not indented
      if (top.empty && top.body_depth == depth + 1 && top.depth == depth && ! framed && ! joined)
          top.body_depth = depth;

      bool ended =
        depth < (top.body_depth == -1 ? top.depth : top.body_depth);

      ended |= framed                 && top.depth >= depth;
      ended |= heading && top.heading && top.depth >= depth;

      if (! ended)
      {
        // The first item can be indented further than others
        if (top.body_depth == -1 && ! joined)
            top.body_depth = std::min (depth, top.depth + 1);

        if (depth >= top.body_depth && top.body_depth != -1)
            top.empty = false;

        break;
      }

      s.sections.pop_back ();
    }
  }

  std::string
  to_utf8 (const std::wstring& text)
  {
    return SK_WideCharToUTF8 (text);
  }

  void
  add_names_of (state_s& s, words_s& words, const void* value)
  {
    if (value == nullptr)
      return;

    if (const auto* parameter = sk::iParameter::find (value); parameter != nullptr)
    {
      words.add (to_utf8 (parameter->get_section     ()));
      words.add (to_utf8 (parameter->get_key         ()));
      words.add (to_utf8 (parameter->get_description ()));
    }

    if (const auto it = s.console_names.find (value); it != s.console_names.cend ())
      words.add (it->second);

    s.recording.values.emplace (value);
  }

  int
  record (state_s& s, kind_e kind, ImGuiID id, const char* label, const char* label_end = nullptr)
  {
    entry_s entry;

    entry.id      = id;
    entry.kind    = kind;
    entry.section = s.sections.empty () ? -1 : s.sections.back ().index;
    entry.row     = s.groups.back ().row;
    entry.page    = s.page;

    if (label != nullptr)
    {
      const std::string_view text =
        label_end != nullptr ? std::string_view (label, label_end - label) :
                               std::string_view (label);

      entry.words.add (text);

      if (kind != kind_e::Text)
      {
        const char* key =
          strstr (label, "###");

        for (const auto& extra : SK_Search_Items)
        {
          if (0 == strcmp (extra.label, key != nullptr ? key : label))
          {
            entry.words.add (extra.words);
            entry.note = extra.note;
          }
        }
      }
    }

    const int index =
      sk::narrow_cast <int> (s.recording.entries.size ());

    s.recording.entries.push_back (std::move (entry));
    s.recording.lookup.emplace    (id, index);
    s.last_entry = index;

    return index;
  }

  void
  add_words (state_s& s, const char* text, const char* text_end = nullptr)
  {
    if (s.last_entry < 0 || text == nullptr)
      return;

    s.recording.entries [s.last_entry].words.add (
      text_end != nullptr ? std::string_view (text, text_end - text) : std::string_view (text)
    );
  }

  // Applies the search to the index
  void
  resolve (state_s& s)
  {
    auto& entries = s.index.entries;

    std::fill_n (s.matches, (int)Page::Count, 0);

    const uint32_t all =
      s.query.all ();

    // Text belongs to the item that it is next to, preferably the one after it
    std::unordered_map <int, std::vector <int>> rows;

    for (int i = 0; i < (int)entries.size (); ++i)
    {
      auto& e = entries [i];

      e.mask    = s.query.match (e.words);
      e.shown   = e.whole = e.opens = false;
      e.matches = e.total = 0;

      if (e.kind != kind_e::Text || e.row > 0)
        rows [e.row].push_back (i);
    }

    std::vector <int> owner (entries.size (), -1);

    for (auto& [row, members] : rows)
    {
      int last = -1;

      for (auto it = members.rbegin (); it != members.rend (); ++it)
      {
        if (entries [*it].kind != kind_e::Text) last       = *it;
        else                                    owner [*it] = last;
      }

      last = -1;

      for (const int i : members)
      {
        if      (entries [i].kind != kind_e::Text) last      = i;
        else if (owner   [i]      == -1)           owner [i] = last;
      }

      for (const int i : members)
      {
        if (owner [i] != -1 && entries [owner [i]].kind == kind_e::Item)
          entries [owner [i]].mask |= entries [i].mask;
      }
    }

    // Sections come before what is in them
    std::vector <uint32_t> titles (entries.size (), 0);

    for (int i = 0; i < (int)entries.size (); ++i)
    {
      auto& e = entries [i];

      const uint32_t above       = e.section >= 0 ? titles  [e.section]       : 0;
      const bool     above_whole = e.section >= 0 ? entries [e.section].whole : false;

      if (e.kind == kind_e::Section)
      {
        titles [i] = e.mask | above;
        e.whole    = above_whole || titles [i] == all;
        e.opens    = e.whole && e.mask != 0;
        e.shown    = e.whole;
      }

      else if (e.kind == kind_e::Item || owner [i] == -1)
      {
        const bool matches =
          (e.mask | above) == all && (e.mask != 0 || above_whole);

        e.shown = matches || above_whole;

        for (int section = e.section; section >= 0; section = entries [section].section)
        {
          auto& up = entries [section];

          if (e.kind == kind_e::Item) up.total++;
          if (e.shown)
          {
            if (e.kind == kind_e::Item) up.matches++;

            up.shown  = true;
            up.opens |= matches && e.mask != 0;
          }
        }

        if (e.shown && e.kind == kind_e::Item)
          s.matches [(int)e.page]++;
      }
    }

    for (int i = 0; i < (int)entries.size (); ++i)
    {
      auto& e = entries [i];

      if (e.kind == kind_e::Text && owner [i] != -1)
        e.shown = entries [owner [i]].shown;

      // Only texts match
      if (e.shown && e.kind != kind_e::Item && s.matches [(int)e.page] == 0)
        s.matches [(int)e.page] = 1;
    }

    s.ini_only.clear ();

    for (const auto& [variable, parameter] : sk::iParameter::get_all ())
    {
      if (s.index.values.contains (variable))
        continue;

      words_s words;
              words.add (to_utf8 (parameter->get_section     ()));
              words.add (to_utf8 (parameter->get_key         ()));
              words.add (to_utf8 (parameter->get_description ()));

      if (s.query.match (words) == all)
        s.ini_only.emplace_back (variable, parameter);
    }

    std::sort ( s.ini_only.begin (), s.ini_only.end (),
      [](const auto& a, const auto& b)
      {
        return std::tie (a.second->get_section (), a.second->get_key ()) <
               std::tie (b.second->get_section (), b.second->get_key ());
      }
    );
  }

  void
  finish_card (state_s& s)
  {
    if (s.card.id == 0)
      return;

    s.card_heights [s.card.id] =
      std::max (0.0f, s.groups.back ().good.cursor_y - s.card.top - ImGui::GetStyle ().ItemSpacing.y);

    s.card.id = 0;
  }

  // Behind everything in the section, so its height is that of the last frame
  void
  begin_card (state_s& s, ImGuiID id)
  {
    finish_card (s);

    auto*       w       = window ();
    const auto& style   = ImGui::GetStyle ();
    const float outside = IM_TRUNC (w->WindowPadding.x * 0.5f);

    s.card.id  = id;
    s.card.top = w->DC.CursorPos.y;

    const auto it =
      s.card_heights.find (id);

    if (it != s.card_heights.cend () && it->second > ImGui::GetFrameHeight () * 1.5f)
    {
      const ImVec2 min (w->WorkRect.Min.x - outside + 1.0f, s.card.top),
                   max (w->WorkRect.Max.x + outside,        s.card.top + it->second + style.ItemSpacing.y);

      w->DrawList->AddRectFilled (min, max, ImGui::GetColorU32 (ImVec4 (0.106f, 0.122f, 0.157f, 0.80f)), style.FrameRounding);
      w->DrawList->AddRect       (min, max, ImGui::GetColorU32 (ImGuiCol_Border),                        style.FrameRounding);
    }
  }

  // Titles of the pages, above their search results
  void
  title_page (state_s& s)
  {
    if (! s.active || std::exchange (s.titled [(int)s.page], true))
      return;

    SK_ImGui_Filter.Nested++;

    s.page_top [(int)s.page] = ImGui::GetCursorPosY ();

    if (s.scroll_to == (int)s.page)
    {
      ImGui::SetScrollY (s.page_top [(int)s.page]);
      s.scroll_to = -1;
    }

    ImGui::Spacing     ();
    ImGui::TextColored (ImVec4 (0.55f, 0.77f, 1.0f, 1.0f), "%s", SK::ControlPanel::Layout::GetPageName (s.page));

    SK_ImGui_Filter.Nested--;
  }

  // Before something is drawn that has not been asked for
  void
  show_note (state_s& s, const entry_s* entry)
  {
    if (! s.active || entry == nullptr || entry->note == nullptr || s.groups.back ().row_shown)
      return;

    // Only if it isn't found by its own name anyway
    SK_ImGui_Filter.Nested++;
    ImGui::PushStyleColor (ImGuiCol_Text, ImVec4 (0.62f, 0.67f, 0.76f, 1.0f));
    ImGui::Text           (ICON_FA_MOUSE "  %s", entry->note);
    ImGui::PopStyleColor  ();
    SK_ImGui_Filter.Nested--;
  }
}


// =====================================================================================================================
//
//  Called by ImGui, for the window that is filtered
//
// =====================================================================================================================

bool
SK_ImGui_SkipItemEx (const char* label, const void* value, const char* details)
{
  auto& s = state ();

  if (s.in_tooltip || s.in_child > 0)
  {
    if (SK_ImGui_Filter.Indexing)
    {
      add_words (s, label);
      add_words (s, details);
    }

    clear_last_item ();
    return true;
  }

  s.has_content [(int)s.page] = true;

  if (value == nullptr)
      value = s.next_value;

  s.next_value = nullptr;

  const ImGuiID id =
    window ()->GetID (label);

  if (is_plain (s))
  {
    if (value != nullptr && (id == GImGui->HoveredIdPreviousFrame || (id == GImGui->NavId && ! GImGui->NavDisableHighlight)))
      s.hovered = value;

    return false;
  }

  if (! s.active)
    return hide_item (s);

  leave_sections (s);

  const entry_s* known = s.index.find (id);
  const mode_e   how   = mode (s);

  if (known == nullptr && s.unknown.insert (id).second)
    s.outdated = true;

  // Not in the index yet
  const bool unknown_match = known == nullptr && how == mode_e::Filter && [&]
  {
    words_s words;
            words.add (label);

    return s.query.match (words) == s.query.all ();
  }();

  const bool shown =
    how == mode_e::Show || (how == mode_e::Filter && (known != nullptr ? known->shown : unknown_match));

  if (shown)
  {
    title_page (s);
    show_note  (s, known);
  }

  place_item (s, shown);

  s.last_id = id;
  s.texts   = 0;

  if (SK_ImGui_Filter.Indexing)
  {
    const int index =
      record (s, kind_e::Item, id, label);

    auto& words =
      s.recording.entries [index].words;

    if (details != nullptr)          words.add (details);
    if (! s.next_details.empty ())   words.add (s.next_details);

    add_names_of (s, words, value);
  }

  s.next_details.clear ();

  if (! shown)
    return hide_item (s);

  if (value != nullptr && (id == GImGui->HoveredIdPreviousFrame || (id == GImGui->NavId && ! GImGui->NavDisableHighlight)))
    s.hovered = value;

  return false;
}

bool
SK_ImGui_SkipTextEx (const char* text, const char* text_end)
{
  auto& s = state ();

  if (s.in_tooltip || s.in_child > 0)
  {
    if (SK_ImGui_Filter.Indexing)
      add_words (s, text, text_end);

    clear_last_item ();
    return true;
  }

  s.has_content [(int)s.page] = true;

  if (is_plain (s))
    return false;

  if (! s.active)
    return hide_item (s);

  leave_sections (s);

  // Texts have no ID and often change, but they come after the same item
  const int     number = ++s.texts;
  const ImGuiID id     = ImHashData (&number, sizeof (number), s.last_id ^ (ImGuiID)s.page);

  const entry_s* known = s.index.find (id);
  const mode_e   how   = mode (s);
  const bool     shown = how == mode_e::Show || (how == mode_e::Filter && known != nullptr && known->shown);

  if (shown)
    title_page (s);

  place_item (s, shown);

  if (SK_ImGui_Filter.Indexing)
    record (s, kind_e::Text, id, text, text_end);

  return shown ? false : hide_item (s);
}

bool
SK_ImGui_SkipLayoutEx (bool item)
{
  auto& s = state ();

  if (s.in_tooltip || s.in_child > 0)
    return true;

  if (is_plain (s))
    return false;

  if (! s.active)
    return hide_item (s);

  leave_sections (s);

  const bool shown =
    mode (s) == mode_e::Show;

  if (! item)
    return ! shown;

  place_item (s, shown);

  return shown ? false : hide_item (s);
}

// SeparatorText
bool
SK_ImGui_SkipHeadingEx (const char* label)
{
  auto& s = state ();

  if (s.in_tooltip || s.in_child > 0)
  {
    if (SK_ImGui_Filter.Indexing)
      add_words (s, label);

    return true;
  }

  if (is_plain (s))
  {
    s.has_content [(int)s.page] = true;
    return false;
  }

  if (! s.active)
    return hide_item (s);

  leave_sections (s, false, true);

  const ImGuiID  id    = window ()->GetID (label) ^ 0x5EC710U;
  const entry_s* known = s.index.find (id);
  const mode_e   how   = mode (s);
  const bool     shown = how == mode_e::Show || (how == mode_e::Filter && known != nullptr && known->shown);

  if (shown)
    title_page (s);

  place_item (s, shown);

  s.last_id = id;
  s.texts   = 0;

  section_s section;

  section.id      = id;
  section.index   = SK_ImGui_Filter.Indexing ? record (s, kind_e::Section, id, label) : -1;
  section.depth   = window ()->DC.TreeDepth;
  section.heading = true;
  section.hide    = how == mode_e::Hide;
  section.whole   = how == mode_e::Show || (known != nullptr && known->whole);

  s.sections.push_back (section);

  return shown ? false : hide_item (s);
}

// CollapsingHeader and TreeNode
bool
SK_ImGui_SkipHeaderEx (ImGuiID id, ImGuiTreeNodeFlags* flags, const char* label, const char* label_end, bool* is_open)
{
  auto& s = state ();

  *is_open = false;

  if (s.in_tooltip || s.in_child > 0)
  {
    if (SK_ImGui_Filter.Indexing)
      add_words (s, label, label_end);

    clear_last_item ();
    *is_open = SK_ImGui_Filter.Indexing;
    return true;
  }

  s.has_content [(int)s.page] = true;

  const bool framed       = (*flags & ImGuiTreeNodeFlags_Framed) != 0;
  const int  depth        = window ()->DC.TreeDepth;
  const bool keep_running = std::exchange (s.keep_running, false);

  const auto open_for_user = [&]
  {
    auto* storage =
      s.active ? s.open_backup : window ()->DC.StateStorage;

    return storage->GetInt (id, (*flags & ImGuiTreeNodeFlags_DefaultOpen) ? 1 : 0) != 0;
  };

  const auto dress = [&]
  {
    auto& colors = ImGui::GetStyle ().Colors;

    if (! framed)
      return;

    if (depth == 0)
    {
      begin_card (s, id);

      colors [ImGuiCol_Header]        = ImVec4 (0.145f, 0.169f, 0.220f, 0.95f);
      colors [ImGuiCol_HeaderHovered] = ImVec4 (0.180f, 0.227f, 0.318f, 1.00f);
      colors [ImGuiCol_HeaderActive]  = ImVec4 (0.200f, 0.275f, 0.420f, 1.00f);
    }

    else
    {
      colors [ImGuiCol_Header]        = ImVec4 (0.145f, 0.169f, 0.220f, 0.55f);
      colors [ImGuiCol_HeaderHovered] = ImVec4 (0.180f, 0.227f, 0.318f, 0.90f);
      colors [ImGuiCol_HeaderActive]  = ImVec4 (0.200f, 0.275f, 0.420f, 0.90f);
    }
  };

  if (is_plain (s))
  {
    // Whoever chose a page wants to see what is on it
    if (framed && depth == 0)
      *flags |= ImGuiTreeNodeFlags_DefaultOpen;

    dress ();
    return false;
  }

  if (! s.active)
  {
    *is_open = keep_running && open_for_user ();
    return hide_item (s);
  }

  leave_sections (s, framed);

  const entry_s* known = s.index.find (id);
  const mode_e   how   = mode (s);
  const bool     shown = how == mode_e::Show || (how == mode_e::Filter && known != nullptr && known->shown);

  if (known == nullptr && s.unknown.insert (id).second)
    s.outdated = true;

  if (shown)
    title_page (s);

  place_item (s, shown);

  s.last_id = id;
  s.texts   = 0;

  section_s section;

  section.id     = id;
  section.index  = SK_ImGui_Filter.Indexing ? record (s, kind_e::Section, id, label, label_end) : -1;
  section.depth  = depth;
  section.framed = framed;
  section.hide   = ! shown;
  section.whole  = how == mode_e::Show || (known != nullptr && known->whole);
  section.opens  = known != nullptr && known->opens;

  if ((*flags & ImGuiTreeNodeFlags_NoTreePushOnOpen) == 0)
    section.body_depth = depth + 1;

  if (! shown)
  {
    // To find out what is in it
    *is_open =
      SK_ImGui_Filter.Indexing || (keep_running && open_for_user ());

    if (*is_open)
      s.sections.push_back (section);

    return hide_item (s);
  }

  s.sections.push_back (section);

  if (section.opens)
    *flags |= ImGuiTreeNodeFlags_DefaultOpen;

  dress ();

  return false;
}

// Returns whether the code in the section has to run
bool
SK_ImGui_EnterHeaderEx (bool is_open)
{
  auto& s = state ();

  if (! s.active || s.sections.empty ())
    return is_open;

  auto& section =
    s.sections.back ();

  if (const auto* known = s.index.find (section.id); known != nullptr && known->total > 0 && section.framed)
  {
    auto*       w    = window ();
    const auto& rect = GImGui->LastItemData.DisplayRect;

    const std::string count =
      known->matches == known->total ? std::to_string (known->total)
                                     : std::format ("{} of {}", known->matches, known->total);

    const ImVec2 size =
      ImGui::CalcTextSize (count.c_str ());

    w->DrawList->AddText (
      ImVec2 (rect.Max.x - size.x - ImGui::GetFontSize () * 0.5f, rect.Min.y + (rect.GetHeight () - size.y) * 0.5f),
        ImGui::GetColorU32 (ImGuiCol_TextDisabled), count.c_str ()
    );
  }

  if (is_open)
    return true;

  if (! SK_ImGui_Filter.Indexing)
  {
    s.sections.pop_back ();
    return false;
  }

  section.hide = true;
  return true;
}

bool
SK_ImGui_SkipSameLineEx (void)
{
  auto& s = state ();

  if (s.in_tooltip || s.in_child > 0)
    return true;

  if (is_plain (s))
    return false;

  auto& group =
    s.groups.back ();

  group.joined = true;

  return ! (s.active && group.row_shown);
}

bool
SK_ImGui_SkipColumnsEx (bool* border)
{
  const auto& s = state ();

  if (s.in_tooltip || s.in_child > 0)
    return true;

  // There may be nothing left between the lines
  if (border != nullptr && mode (s) != mode_e::Show)
    *border = false;

  return false;
}

void
SK_ImGui_EnterGroupEx (void)
{
  auto& s = state ();

  if (s.in_tooltip || s.in_child > 0 || is_plain (s))
    return;

  group_s group;

  if (s.groups.back ().joined)
    group.rows_beside = s.groups.back ().rows_last;

  save_layout (group.good);

  s.groups.push_back (std::move (group));
}

bool
SK_ImGui_SkipGroupEx (void)
{
  auto& s = state ();

  if (s.in_tooltip || s.in_child > 0)
    return true;

  if (is_plain (s) || s.groups.size () < 2)
    return false;

  const bool any_shown = s.groups.back ().any_shown;
  auto       rows      = std::move (s.groups.back ().rows);

  s.groups.pop_back ();

  // Not a row of its own, those in it already have numbers
  auto& outer = s.groups.back ();

  if (! std::exchange (outer.joined, false))
  {
    outer.row_shown = false;
    outer.row       = rows.empty () ? ++s.row : rows.front ();
    outer.rows.insert (outer.rows.end (), rows.begin (), rows.end ());
  }

  outer.row_shown |= any_shown;
  outer.any_shown |= any_shown;
  outer.rows_last  = std::move (rows);

  if (any_shown)
    return false;

  hide_item (s);
  return true;
}

bool
SK_ImGui_SkipChildEx (ImGuiID id)
{
  auto& s = state ();

  if (s.in_tooltip || s.in_child > 0)
  {
    s.in_child++;
    return true;
  }

  s.has_content [(int)s.page] = true;

  if (is_plain (s))
    return false;

  if (! s.active)
  {
    s.in_child = 1;
    return true;
  }

  leave_sections (s);

  const entry_s* known = s.index.find (id);
  const mode_e   how   = mode (s);
  const bool     shown = how == mode_e::Show || (how == mode_e::Filter && known != nullptr && known->shown);

  if (shown)
    title_page (s);

  place_item (s, shown);

  s.last_id = id;
  s.texts   = 0;

  if (SK_ImGui_Filter.Indexing)
  {
    const int index =
      record (s, kind_e::Item, id, nullptr);

    // What is drawn in another window can't be recorded, but it was before
    if (shown && known != nullptr)
      s.recording.entries [index].words = known->words;
  }

  if (shown)
    return false;

  s.in_child = 1;
  return true;
}

bool
SK_ImGui_SkipEndChildEx (void)
{
  auto& s = state ();

  if (s.in_child == 0)
    return false;

  if (--s.in_child == 0 && ! s.in_tooltip)
    hide_item (s);

  return true;
}

// To collect the text of tooltips, items have to believe that the mouse is over them
bool
SK_ImGui_WantsTooltipEx (ImGuiHoveredFlags flags)
{
  const auto& s = state ();

  if (! s.active || s.in_tooltip || s.in_child > 0 || s.last_entry < 0 || (flags & SK_ImGuiHoveredFlags_NoIndexing))
    return false;

  // Some of these do more than to draw a tooltip
  if (s.page == Page::Game)
    return false;

  return s.page != Page::Platform || (flags & ImGuiHoveredFlags_ForTooltip) != 0;
}

bool
SK_ImGui_BeginTooltipTextEx (void)
{
  auto& s = state ();

  if (! s.active || s.in_tooltip || s.last_entry < 0)
    return false;

  s.in_tooltip     = true;
  s.tooltip_cursor = window ()->DC.CursorPos;
  save_layout (s.tooltip_layout);

  return true;
}

bool
SK_ImGui_EndTooltipTextEx (void)
{
  auto& s = state ();

  if (! s.in_tooltip)
    return false;

  s.in_tooltip = false;
  s.in_child   = 0;

  auto& dc = window ()->DC;

  dc.CursorPos              = s.tooltip_cursor;
  dc.CursorPosPrevLine      = s.tooltip_layout.cursor_pos_prev_line;
  dc.PrevLineSize           = s.tooltip_layout.prev_line_size;
  dc.PrevLineTextBaseOffset = s.tooltip_layout.prev_line_text_base_offset;

  return true;
}

void
SK_ImGui_SetItemValueEx (const void* value)
{
  state ().next_value = value;
}

void
SK_ImGui_AddItemDetailsEx (const char* details)
{
  auto& s = state ();

  if (s.active && details != nullptr)
  {
    s.next_details += details;
    s.next_details += ' ';
  }
}

void
SK_ImGui_LayoutMovedEx (void)
{
  auto& s = state ();

  if (! s.groups.empty ())
    save_layout (s.groups.back ().good);
}

void
SK_ImGui_HighlightTextEx (ImDrawList* draw_list, const ImVec2& pos, const char* text, const char* text_end)
{
  const auto& s = state ();

  if (! s.active || s.query.typed.empty () || text == nullptr)
    return;

  if (text_end == nullptr)
      text_end = text + strlen (text);

  // Most text has no match, so this is only a search
  for (const auto& typed : s.query.typed)
  {
    if (typed.size () < 2)
      continue;

    for (const char* at = text; at + typed.size () <= text_end; ++at)
    {
      if (0 != _strnicmp (at, typed.c_str (), typed.size ()))
        continue;

      const float x0 = pos.x + ImGui::CalcTextSize (text, at).x;
      const float x1 = x0    + ImGui::CalcTextSize (at,   at + typed.size ()).x;

      draw_list->AddRectFilled ( ImVec2 (x0 - 1.0f, pos.y), ImVec2 (x1 + 1.0f, pos.y + ImGui::GetFontSize ()),
                                   ImGui::GetColorU32 (ImVec4 (0.30f, 0.64f, 1.0f, 0.38f)), 3.0f );

      at += typed.size () - 1;
    }
  }
}


// =====================================================================================================================
//
//  For the control panel
//
// =====================================================================================================================

void
SK::ControlPanel::Search::Begin (ImGuiWindow* window_, Page current, const char* query)
{
  auto& s = state ();

  SK_ImGui_Filter = { window_, false, 0 };

  const bool was_active = s.active;
  const bool changed    = s.query.text != query;

  if (changed)
    s.query.parse (query);

  s.active  = ! s.query.terms.empty ();
  s.current = current;

  s.groups.clear        ();
  s.groups.emplace_back ();
  s.sections.clear      ();

  s.in_tooltip   = false;
  s.in_child     = 0;
  s.last_entry   = -1;
  s.last_id      = 0;
  s.texts        = 0;
  s.row          = 0;
  s.next_value   = nullptr;
  s.keep_running = false;
  s.card.id      = 0;
  s.last_hovered = std::exchange (s.hovered, nullptr);

  s.next_details.clear ();
  std::fill_n (s.titled, (int)Page::Count, false);

  const auto& style =
    ImGui::GetStyle ();

  for (int i = 0; i < 3; ++i)
    s.header_colors [i] = style.Colors [ImGuiCol_Header + i];

  save_layout (s.groups.back ().good);

  if (s.active)
  {
    // Which sections the user has opened stays as it is
    s.open_backup =
      std::exchange (window_->DC.StateStorage, &s.open_sections);

    // A setting that was changed can show or hide others, the second time is for those that depend on the last frame
    if (! was_active)
    {
      s.passes = 2;
      s.unknown.clear ();
    }

    if (s.passes == 0 && s.outdated && current_time - s.last_pass > 250)
      s.passes = 1;

    if (GImGui->ActiveIdHasBeenEditedThisFrame && GImGui->ActiveIdWindow == window_)
      s.outdated = true;

    if (changed)
    {
      s.open_sections.Clear ();
      resolve (s);
    }

    if (s.passes > 0)
    {
      s.passes--;
      s.last_pass = current_time;
      s.outdated  = false;
      s.recording = { };

      SK_ImGui_Filter.Indexing = true;

      s.console_names =
        SK_GetCommandProcessor ()->GetVariableNames ();
    }
  }

  SetPage ({ Page::Overview });
}

void
SK::ControlPanel::Search::End (void)
{
  auto& s = state ();

  finish_card (s);

  if (s.active)
    SK_ImGui_Filter.Window->DC.StateStorage = s.open_backup;

  if (SK_ImGui_Filter.Indexing)
  {
    s.index = std::move (s.recording);
    resolve (s);
  }

  auto& style =
    ImGui::GetStyle ();

  for (int i = 0; i < 3; ++i)
    style.Colors [ImGuiCol_Header + i] = s.header_colors [i];

  if (! s.active)
  {
    s.passes    = 0;
    s.scroll_to = -1;
  }

  SK_ImGui_Filter = { };
}

void
SK::ControlPanel::Search::SetPage (std::initializer_list <Page> pages)
{
  auto& s = state ();

  if (SK_ImGui_Filter.Window == nullptr)
    return;

  finish_card (s);

  s.page       = *(pages.end () - 1);
  s.page_shown = std::find (pages.begin (), pages.end (), s.current) != pages.end ();
  s.sections.clear ();
  s.last_entry = -1;
  s.last_id    = 0;
  s.texts      = 0;

  s.groups.back ().joined    = false;
  s.groups.back ().row_shown = false;
}

bool
SK::ControlPanel::Search::IsPageShown (Page page)
{
  const auto& s = state ();

  if (s.active)
    return SK_ImGui_Filter.Indexing || s.matches [(int)page] > 0;

  return s.current == page;
}

bool
SK::ControlPanel::Search::IsActive (void)
{
  return state ().active && SK_ImGui_Filter.Window != nullptr;
}

void
SK::ControlPanel::Search::KeepRunning (void)
{
  state ().keep_running = true;
}

SK::ControlPanel::Search::Unit::Unit (const char* name, const char* keywords)
{
  if (! SK_ImGui_IsFiltering ())
    return;

  shown = ! SK_ImGui_SkipItemEx (name, nullptr, keywords);

  // Nothing in it is an item of its own
  if (shown)
  {
    nested = true;
    SK_ImGui_Filter.Nested++;
  }
}

SK::ControlPanel::Search::Unit::~Unit (void)
{
  if (nested)
    SK_ImGui_Filter.Nested--;
}

int
SK::ControlPanel::Search::CountMatches (Page page)
{
  const auto& s = state ();

  return s.active ? s.matches [(int)page] : 0;
}

int
SK::ControlPanel::Search::CountMatches (void)
{
  int count = 0;

  for (int i = 0; i < (int)Page::Count; ++i)
    count += CountMatches ((Page)i);

  return count;
}

bool
SK::ControlPanel::Search::HasContent (Page page)
{
  return state ().has_content [(int)page];
}

void
SK::ControlPanel::Search::ScrollTo (Page page)
{
  state ().scroll_to = (int)page;
}

const char*
SK::ControlPanel::Search::GetHoveredName (void)
{
  auto& s = state ();

  static const void* named = nullptr;

  if (s.last_hovered == nullptr)
    return "";

  if (std::exchange (named, s.last_hovered) != s.last_hovered)
  {
    s.hovered_name.clear ();

    if (const auto* parameter = sk::iParameter::find (named); parameter != nullptr)
    {
      s.hovered_name =
        to_utf8 (L"[" + parameter->get_section () + L"]  " + parameter->get_key ());
    }

    if (s.console_names.empty ())
        s.console_names = SK_GetCommandProcessor ()->GetVariableNames ();

    if (const auto it = s.console_names.find (named); it != s.console_names.cend ())
    {
      if (! s.hovered_name.empty ())
        s.hovered_name += "      ";

      s.hovered_name += "Console:  " + it->second;
    }
  }

  return s.hovered_name.c_str ();
}

int
SK::ControlPanel::Search::CountINIOnly (void)
{
  const auto& s = state ();

  return s.active ? sk::narrow_cast <int> (s.ini_only.size ()) : 0;
}

void
SK::ControlPanel::Search::DrawINIOnly (void)
{
  const auto& s = state ();

  if (! s.active || s.ini_only.empty ())
    return;

  const auto value_of = [](const void* variable, const sk::iParameter* parameter) -> std::string
  {
    if (parameter->type_ == typeid (bool))         return *static_cast <const bool *>  (variable) ? "true" : "false";
    if (parameter->type_ == typeid (int))          return std::to_string (*static_cast <const int *>     (variable));
    if (parameter->type_ == typeid (int64_t))      return std::to_string (*static_cast <const int64_t *> (variable));
    if (parameter->type_ == typeid (float))        return std::format ("{:g}", *static_cast <const float *> (variable));
    if (parameter->type_ == typeid (std::wstring)) return to_utf8 (*static_cast <const std::wstring *> (variable));

    return "...";
  };

  SK_ImGui_Filter.Nested++;

  ImGui::Spacing     ();
  ImGui::TextColored (ImVec4 (0.55f, 0.77f, 1.0f, 1.0f), "INI Files");

  const std::string label =
    std::format ("{} more in the INI files###SK_CPL_INI_ONLY", s.ini_only.size ());

  ImGui::PushStyleColor (ImGuiCol_Header,        ImVec4 (0.145f, 0.169f, 0.220f, 0.55f));
  ImGui::PushStyleColor (ImGuiCol_HeaderHovered, ImVec4 (0.180f, 0.227f, 0.318f, 0.90f));

  const bool open =
    ImGui::CollapsingHeader (label.c_str (), CountMatches () == 0 ? ImGuiTreeNodeFlags_DefaultOpen : 0);

  ImGui::PopStyleColor (2);

  if (open)
  {
    ImGui::TreePush        ("###SK_CPL_INI_ONLY_LIST");
    ImGui::PushStyleColor  (ImGuiCol_Text, ImVec4 (0.62f, 0.67f, 0.76f, 1.0f));
    ImGui::TextUnformatted ("These have no control in this panel, or none that applies to this game right now.");
    ImGui::PopStyleColor   ();
    ImGui::Spacing         ();

    ImGuiListClipper clipper;
                     clipper.Begin (sk::narrow_cast <int> (s.ini_only.size ()));

    while (clipper.Step ())
    {
      for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
      {
        const auto& [variable, parameter] =
          s.ini_only [i];

        const std::string line =
          std::format ( "[{}]  {} = {}", to_utf8 (parameter->get_section ()), to_utf8 (parameter->get_key ()),
                                         value_of (variable, parameter) );

        ImGui::TextUnformatted (line.c_str ());
        ImGui::SameLine        (0.0f, ImGui::GetFontSize ());
        ImGui::TextDisabled    ("%s", to_utf8 (parameter->get_description ()).c_str ());
      }
    }

    ImGui::TreePop ();
  }

  SK_ImGui_Filter.Nested--;
}
