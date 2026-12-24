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

//
// NieR:Automata: FAR (Fix Automata Rendering) is a separate plug-in, FAR64.dll
//   (https://github.com/SpecialKO/FAR). Special K offers it in the control panel and
//     keeps it up to date; the game's start-up defaults are in config.cpp.
//

#include <SpecialK/stdafx.h>
#include <SpecialK/plugin/plugin_manager.h>

// FAR's plugin.json, as its releases ship it, and how Special K installs it when it is
//   missing: in the background while the game runs, then into the running game (the
//     game's start-up does not wait for a download). FAR is a boot-stage plug-in, as it
//       sets the game's window up before its swap chain, so a notification asks for a
//         restart for that part. The signing key must match the one FAR's releases are
//           signed with.
static constexpr const char* far_plugin_json =
  "{\n"
  "  \"name\":        \"FAR\",\n"
  "  \"title\":       \"FAR (Fix Automata Rendering)\",\n"
  "  \"publisher\":   \"Special K\",\n"
  "  \"dll\":         \"FAR64.dll\",\n"
  "  \"scope\":       \"game\",\n"
  "  \"games\":       [ { \"platform\": \"steam\", \"id\": \"524220\" },\n"
  "                   { \"platform\": \"xbox\",  \"id\": \"39EA002F.NieRAutomataPC\" } ],\n"
  "  \"load_stage\":  \"boot\",\n"
  "  \"loader_lock_safe\": true,\n"
  "  \"api\":         { \"major\": 1, \"min_minor\": 0 },\n"
  "  \"update\":      { \"manifest\": \"https://github.com/SpecialKO/FAR/releases/latest/download/version.ini\",\n"
  "                   \"signing_key\": \"uz//gMmjC+/Z9TfAS6MtBWuuwGZTYEJUBQZV8cl3TxHefddat430sQsJEw1OWGqgAi5IkKUYLDITTVhriJT8cg==\" },\n"
  "  \"live_reload\": true,\n"
  "  \"auto_install\": \"live\"\n"
  "}\n";

void
SK_NieRAutomata_InitPlugin (void)
{
  SK_PlugInManager_AddCatalogEntry (far_plugin_json);
}
