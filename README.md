# Frosted K

**Frosted K** is an unofficial build of
[Special K](https://github.com/SpecialKO/SpecialK): the latest Special K with
this fork's own fixes and features on top, some of which may never be merged
into Special K itself. Special K, with frosting.

## Download

Get the latest build from [**Releases**](../../releases/latest). Each release
has two files:

- `FrostedK_<version>_<build>.zip`: `SpecialK64.dll` and `SpecialK32.dll`.
- `FrostedK_<version>_<build>_debug_symbols.zip`: the matching PDBs, only
  needed for debugging crashes.

Each release's notes list the Special K version it's based on and every change
it adds. A new build is published automatically, usually within an hour,
whenever Special K or one of the changes is updated.

## Installing

The DLLs work like Special K's own, and keep the same file names, so use them
however you use Special K. Local injection is the simplest: copy the DLL that
matches the game into the game's folder, renamed to the API it hooks (for
example `dxgi.dll` or `d3d11.dll`).

If you replace the DLLs of a global (SKIF) install instead, keep in mind that
SKIF's updater may replace them with an official build once a newer Special K
version comes out.

## Telling builds apart

Frosted K identifies itself everywhere Special K shows its version: the
overlay, the control panel, `SpecialK.log` and the INI. For example:

```
Special K v 26.11.4.1 (Frosted K 491bf1c7)
```

The first part is the Special K version it's based on, and the last part is
the build. The DLL's *Details* tab in Explorer shows the same version, and the
description *Special K Modding System (Frosted K)*.

---

# How Frosted K is built

The rest of this page is for the maintainer.

This branch, `automation`, holds no Special K code. It holds the GitHub Action
that builds the **`combined`** branch, which is upstream
[SpecialKO/SpecialK](https://github.com/SpecialKO/SpecialK) `main` with every
branch of this fork merged on top, in alphabetical order, except the ones
excluded in [`exclude.txt`](exclude.txt). The Action then compiles `combined`
and publishes it as Frosted K.

`combined` is rebuilt from scratch and force-pushed every time, so never
commit to it. Fix things on the source branch they belong to.

## When it runs

- **Every hour.** The run only fingerprints its inputs: upstream `main`, each
  included branch and this branch. It rebuilds only when one of them has
  changed, and it pushes only when the resulting content differs from
  `combined`.
- **On demand.** Go to *Actions → 1. Rebuild Frosted K → Run workflow*. Tick
  *force* to rebuild even when nothing changed.

You do not need to sync `main` for `combined` to pick up upstream changes,
because the Action fetches upstream directly.

## Releases

Every build of `combined` is compiled (Release, x64 and Win32) and published as
a GitHub **Release** tagged `frostedk-<sha8>`, titled *Frosted K
&lt;version&gt; (&lt;sha8&gt;)* and marked as the latest release. The same
files are also attached to the workflow run as artifacts.

The name is set at the top of the
[workflow](.github/workflows/rebuild-combined.yml), with `PRODUCT` (titles and
the version string), `SLUG` (file names) and `TAG_PREFIX` (tags).

- **Version stamp:** before compiling, the Action appends
  ` (Frosted K <sha8>)` to `SK_VERSION_STR_A` in
  `include/SpecialK/DLL_VERSION.H`, and adds ` (Frosted K)` to `FileDescription`
  in `resource/Resource.rc`. It changes only the build's working
  copy, never `combined` or any branch. The numeric file version and the
  `ProductName` ("Special K") stay unchanged, because SKIF only recognizes a
  DLL whose product name contains "Special K". The suffix also must not contain
  a dot, because SKIF compares versions by the leading digits of each
  dot-separated part. If upstream ever stops defining `SK_VERSION_STR_A` that
  way, the build fails at this step instead of shipping an unmarked DLL.
- **Already released:** when a run finds that the current `combined` already
  has a release, it builds nothing. The run instead shows a notice and a
  summary that link to that release.
- **No release, nothing changed:** if the current `combined` has no release
  and no input changed since the last attempt, the last compile or publish
  must have failed. The run only warns, so you don't get an email every hour.
  Run the workflow with *force* to try again.
- **Forced run:** compiles again and replaces the assets and notes of the
  existing release.

The tags keep each released `combined` commit available, even after `combined`
itself has been rebuilt. Delete old releases and their tags whenever you like.
Releases tagged `combined-<sha8>` are from before the Frosted K name.

## Full installer and the SKIF update channels

Two manual workflows, ported from
[SpecialKO/SpecialK-Releases](https://github.com/SpecialKO/SpecialK-Releases),
turn a build of `combined` into a full Special K installer and offer it in
SKIF's updater on its own channels:

| Channel (shown in SKIF)                   | Name in `repository.json` | Gets                     |
|-------------------------------------------|---------------------------|--------------------------|
| **Frosted K (Claude K; nightly builds)**  | `Frosted K Nightly`       | every build you publish  |
| **Frosted K (Claude K; stale)**           | `Frosted K`               | builds you promote to it |

SKIF stores a channel's name in the registry, so a name must never change once
something was published to it; the description can.

- **2. Build Frosted K installer**
   ([`build-installer.yml`](.github/workflows/build-installer.yml)). Builds
   `combined` (or the branch, tag or commit in *specialk_ref*) with the same
   Frosted K stamp as above, plus SKIF, SKIFsvc, SKIV and XInput_HID from
   SpecialKO's `pre-release` branch, like the official Discord installer (or
   `release`, or per-repo refs),
   and compiles SpecialKO/Installer's `SpecialK.iss`. The installer is named
   `FrostedK_<version>_<sha8>.exe`, so it can never collide with an official
   `SpecialK_<version>.exe`, on the CDN or in SKIF's download folder. It is
   released as `frostedk-installer-<sha8>`, which is never marked latest, with
   `build-info.json` and `ReleaseNotes.txt` (the branches merged, then
   Special K's changelog section and SKIF/SKIV changes since the previous
   installer release).

   To ship another build of a commit that is already on the CDN, e.g. with a
   newer SKIF or SKIV, enter a *build_label* such as `hotfix2` (letters,
   digits, `-` and `_`). The build is then named
   `FrostedK_<version>_<sha8>_hotfix2.exe` and released as
   `frostedk-installer-<sha8>-hotfix2`. Without a label, the run stops before
   building if that commit's installer is already on the CDN.
- **3. Publish Frosted K installer to CDN**
   ([`publish-cdn.yml`](.github/workflows/publish-cdn.yml)). Uploads that
   installer to `sk-data.special-k.info/repository/` and adds it to the
   shared `repository.json`, on the Frosted K channels ticked: *nightly*
   (ticked by default) and *stale*. Running it again for a published build
   only adds the newly ticked channels, e.g. to promote a nightly build to
   stale. The first publish to a channel also adds the channel. *Dry run* is
   ticked by default; untick it to actually publish. Leave *tag* blank for
   the newest installer release.

   It needs the `DO_ACCESS_KEY`, `DO_SECRET_KEY`, `DO_SPACE_NAME` and
   `DO_SPACE_REGION` secrets (repository or `cdn` environment), the same as
   SpecialK-Releases uses. The workflow refuses any change to the entries of
   a channel that isn't ticked, refuses to overwrite an installer already on the CDN,
   and refuses to upload `repository.json` if it changed during the run.

Each entry is named after the DLL's version string, e.g.
`26.11.26 (Frosted K 491bf1c7)`, plus the build label if there is one
(`26.11.26 (Frosted K 491bf1c7 hotfix2)`), so every build is its own entry.
SKIF compares only the numbers of the name, so it treats every build of the
same Special K version, Frosted K or official, as the same version. SKIF
builds from SpecialKO/SKIF `69ff62d7` on tell them apart by the installer's
SHA256: they record the SHA256 of the installer they run and offer another
installer of the same version as an update, such as the next Frosted K build
of 26.11.26, or the other channel's build after switching between Frosted K
and an official channel. That needs an install SKIF made itself: after an
installer was run by hand, SKIF only offers the next Special K version, or
the other channel's build when switching channels.

The fork's own *Builds* workflow does not run for `combined`, because pushes
made by an Action never trigger other workflows.

## Which branches are included

All of them by default: a new branch is included on the next run (within the
hour). To keep a branch out, add its name or a glob pattern to
[`exclude.txt`](exclude.txt) on this branch. `*` also matches `/`, so
`wip/*` excludes a whole folder. `automation` and `combined` are always
excluded.

Each run's summary lists the branches it merged. To preview locally which
branches would be included, run `bash rebuild.sh --list`.

A branch that is already part of upstream `main` (for example after its pull
request was merged) has nothing left to add, so it gets no merge commit and
does not appear in the release notes. The run marks it with ⏭️ and a notice;
delete the branch or add it to `exclude.txt`.

Keep in mind that every branch you push gets merged. A branch that conflicts
with another one, or doesn't compile, fails the run until you exclude it or
fix it, and `combined` keeps its last good state in the meantime.

## Overlapping branches

Two branches that make the *same* change (such as one fix committed to both)
don't conflict: git keeps a single copy and moves on. After each merge, the run
therefore compares what the branch changes with what the merge contributed. If
some of the branch's lines were already there, it shows a warning, and the
summary lists those lines and the branches they probably came from. The run
doesn't fail, because `combined` itself is fine.

Usually one of the branches should absorb the other. Delete the other one or
add it to `exclude.txt`. Blank lines are ignored, and different code for the
same bug isn't detected.

## Merge conflicts

Known conflicts are resolved automatically from [`rr-cache/`](rr-cache), using
git's `rerere`. A new conflict makes the run fail. The run's summary shows the
conflicting diff, and GitHub emails you about the failure. The same inputs are
not retried every hour.

To fix a conflict:

- **Fix it on a source branch.** For example, rebase one branch so the two no
  longer clash. Or:
- **Record a resolution.** Run `rebuild.sh` locally (Git Bash works), from a
  clone with `core.autocrlf=false`:

  ```sh
  git clone -c core.autocrlf=false https://github.com/Aemony/SpecialK
  cd SpecialK
  git worktree add ../automation automation
  cd ../automation
  bash rebuild.sh           # stops at the conflict and prints where
  # resolve it in that folder, then: git add -A && git commit --no-edit
  bash rebuild.sh           # replays the resolution and saves it into rr-cache/
  git add rr-cache && git commit -m "Record resolution" && git push
  ```

  `PUSH=1 bash rebuild.sh` also pushes the result, so you don't have to wait
  for the Action.

## Recorded resolutions

| Branches | File | Resolution |
|---|---|---|
| `fix/winevent-hook-on-window-thread` + `fix/yakuza-kiwami` | `src/window.cpp`, start of `SK_DetourWindowProc` | Keep both: the deferred WinEvent hook install, then the Yakuza `WM_SIZE` filter |
| `fix/edf41-radial-menu-click` + `fix/pop-2008-hdr-startup-crash` | `include/SpecialK/config.h` (`SK_GAME_ID`), `src/config.cpp` (exe → game ID table) | Keep both new game IDs, EDF41 first (with a comma added after its table entry) |
| `fix/edf41-radial-menu-click` + `fix/iw7-copy-protection` + `fix/pop-2008-hdr-startup-crash` | `include/SpecialK/config.h` (`SK_GAME_ID`), `src/config.cpp` (exe → game ID table) | Keep all three new game IDs in the order EDF41, IW7, PoP 2008 (with commas added after the EDF41 and IW7 table entries). Recorded twice: once for the IW7 merge, and once for the PoP 2008 merge on top of it |
| `fix/edf41-radial-menu-click` + `fix/iw7-copy-protection` + `fix/pop-2008-hdr-startup-crash` + `fix/wot-typed-backbuffer` | `include/SpecialK/config.h` (`SK_GAME_ID`), `src/config.cpp` (exe → game ID table) | Keep all four new game IDs, World of Tanks last (with a comma added after the PoP 2008 table entry) |
| `feat/d3d9-texmod` + `improve/d3d9-skip-dxgi-hooks` | `src/diagnostics/load_library.cpp`, `SK_TraceLoadLibrary` before the `hCallingMod != SK_GetDLL ()` block | Keep both: the `SK_D3D9_HookD3DX9 (true)` call, then the DXGI application-load check |
| `feat/d3d10-prototype` + `feat/nier-automata-far-plugin` | `SpecialK.vcxproj`, the `ClInclude` list before `imgui_d3d11.h` | Keep the new `imgui_d3d10.h` entry and drop `include\SpecialK\plugin\nier.h`, which the FAR branch deletes |
| `feat/external-plugin-architecture` + `feat/notification-export` | `SpecialK.def`, after `SKX_SetPluginName` | Keep both exports: `SKX_GetPlugInAPI`, then `SKX_CreateNotification` |
| `feat/external-plugin-architecture` + `improve/d3d9-skip-dxgi-hooks` | `src/input/dinput8.cpp`, the includes after `stdafx.h` | Keep both: `plugin/plugin_api.h`, then `render/dxgi/dxgi_util.h` |

When resolving by hand on Windows, edit with something that keeps the files'
CRLF line endings. Git Bash's `sed -i` silently converts them to LF unless
you pass `-b`.
