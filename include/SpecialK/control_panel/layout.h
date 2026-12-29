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

#ifndef __SK__CPL_LAYOUT_H__
#define __SK__CPL_LAYOUT_H__

#include <SpecialK/control_panel/search.h>

#include <functional>

namespace SK
{
  namespace ControlPanel
  {
    // The window of the control panel: search field and menus at the top, categories on the left, and what
    //   is on the current page, or was found, on the right. Everything between Begin and End is drawn there.
    namespace Layout
    {
      void Begin (const char* title, bool* open, const std::function <void (void)>& menus);
      void End   (void);

      // Framerate, resolution and so on at a glance
      void DrawStatus (void);

      const char* GetPageName (Page page);
    };
  };
};

#endif /* __SK__CPL_LAYOUT_H__ */
