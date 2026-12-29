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

#ifndef __SK__CPL_SEARCH_H__
#define __SK__CPL_SEARCH_H__

#include <initializer_list>

struct ImGuiWindow;

namespace SK
{
  namespace ControlPanel
  {
    // Categories on the left side of the control panel, in this order
    enum class Page
    {
      Overview,
      Game,
      Framerate,
      Graphics,
      Display,
      Input,
      Sound,
      OSD,
      Screenshots,
      Notifications,
      PlugIns,
      Platform,
      Compatibility,
      Interface,

      Count
    };

    // Hides what isn't on the current page, or what doesn't match the search.
    //
    //   New settings need nothing for this. Their label, tooltip, INI key and console variable
    //     are found on their own; synonyms are in a table at the top of search.cpp.
    namespace Search
    {
      // What follows belongs to these pages. Search results are listed under the last one.
      void SetPage     (std::initializer_list <Page> pages);

      // True if something on that page may be visible in this frame, for what should not run otherwise
      bool IsPageShown (Page page);

      // True while the user is searching. Sections can be open then without the user having opened them, so
      //   code that changes a setting or starts something because its section is open has to check this.
      bool IsActive    (void);

      // The code in the next section runs while its page is hidden too, unless the user closed that section
      void KeepRunning (void);

      // For things that can only be drawn as a whole, such as graphs. Draw them if this is true:
      //
      //     if (Search::Unit unit ("Frame Pacing Graph", "stutter percentile"); unit) { ... }
      class Unit
      {
      public:
         Unit (const char* name, const char* keywords = nullptr);
        ~Unit (void);

        Unit (const Unit&)            = delete;
        Unit& operator= (const Unit&) = delete;

        explicit operator bool (void) const noexcept { return shown; }

      private:
        bool nested = false;
        bool shown  = true;
      };


      //
      // For the layout of the control panel (layout.cpp)
      //
      void Begin        (ImGuiWindow* window, Page current, const char* query);
      void End          (void);

      int  CountMatches (Page page);      // Settings, or texts if there are only those
      int  CountMatches (void);
      bool HasContent   (Page page);      // False if nothing was ever drawn on it, such as no game plug-in
      void ScrollTo     (Page page);      // Shows the results of that page
      int  CountINIOnly (void);           // Settings that match, but have no control that is shown
      void DrawINIOnly  (void);

      // INI key and console variable of the setting under the mouse cursor or gamepad focus, or ""
      const char* GetHoveredName (void);
    };
  };
};

#endif /* __SK__CPL_SEARCH_H__ */
