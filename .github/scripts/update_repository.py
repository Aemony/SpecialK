#!/usr/bin/env python3
"""
Add a Special K version to SKIF's repository.json, or add update channels
("Branches") to a version that is already listed.

repository.json is maintained by hand, so it is edited as text rather than
re-serialised: a new entry is inserted at the top of "Main" -> "Versions" in
the file's own style (indentation, line endings, inline "Branches" array), and
a promotion only rewrites that one entry's "Branches" line. Everything else
stays byte-for-byte identical. The result is parsed again and compared with
the expected data before it is written, so a bad edit never reaches the CDN.

SKIF offers each user the top-most entry listed for their channel, so the
script refuses changes that would not take effect, or that would offer a
channel an older version than it already has.

Frosted K changes (this copy lives on Aemony/SpecialK's automation branch):

  * A version name may carry text after the number, e.g.
    "26.11.26 (Frosted K 491bf1c7)", the ProductVersion of a Frosted K DLL
    (plus a build label for another build of the same commit). SKIF compares
    only the leading digits of each part, and tells builds of the same
    version apart by the installer's SHA256.
  * Several builds of the same Special K version are different entries, so a
    channel may move to another build of the same version; only moving it to
    an older version is refused.
  * --new-channel NAME=DESCRIPTION adds a channel to "Main" -> "Branches"
    the first time a version is published to it. Other channels are never
    touched.

Exit codes: 0 = written (or nothing to do, see --github-output), 1 = refused.
"""

import argparse
import copy
import difflib
import json
import re
import sys

CHANNEL_ORDER = ["Discord", "Website", "Ancient"]


def fail(msg):
    print(f"::error::{msg}", file=sys.stderr)
    sys.exit(1)


def version_key(name):
    """Compare like SKIF_Util_CompareVersionStrings: numeric, dot-separated."""
    parts = []
    for p in name.split("."):
        m = re.match(r"\d+", p)
        parts.append(int(m.group()) if m else 0)
    while parts and parts[-1] == 0:
        parts.pop()
    return parts


def order_channels(channels):
    known = [c for c in CHANNEL_ORDER if c in channels]
    return known + sorted(c for c in channels if c not in CHANNEL_ORDER)


def top_of(versions, channel, skip_index=None):
    for i, v in enumerate(versions):
        if i != skip_index and channel in v.get("Branches", []):
            return i, v
    return None, None


def jstr(s):
    # Match the file: raw UTF-8 (e.g. "™"), no escaped slashes
    return json.dumps(s, ensure_ascii=False)


def branches_inline(channels):
    return "[ " + ", ".join(jstr(c) for c in channels) + " ]"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--input", required=True)
    ap.add_argument("--output", required=True)
    ap.add_argument("--version", required=True)
    ap.add_argument("--channels", required=True, help="Comma-separated, e.g. Discord,Website")
    ap.add_argument("--new-channel", action="append", default=[], metavar="NAME=DESCRIPTION",
                    help="Add this channel to Main.Branches if it is published to and missing (repeatable)")
    ap.add_argument("--installer-url", required=True)
    ap.add_argument("--sha256", required=True)
    ap.add_argument("--description", required=True)
    ap.add_argument("--notes-file", help="Release notes (required when adding a new version)")
    ap.add_argument("--summary", help="Write a Markdown summary of the change here")
    ap.add_argument("--github-output", help="Append changed=true|false here")
    a = ap.parse_args()

    version = a.version.strip()
    if not re.fullmatch(r"\d+(\.\d+)+( \([^()\r\n]+\))?", version):
        fail(f"'{version}' does not look like a Special K version number")
    sha = a.sha256.strip().lower()
    if not re.fullmatch(r"[0-9a-f]{64}", sha):
        fail("SHA256 must be 64 hex characters")
    channels = order_channels({c.strip() for c in a.channels.split(",") if c.strip()})
    if not channels:
        fail("No update channel selected")
    definitions = {}
    for d in a.new_channel:
        name, sep, description = d.partition("=")
        if not sep or not name.strip() or not description.strip():
            fail(f"--new-channel needs NAME=DESCRIPTION, got '{d}'")
        definitions[name.strip()] = description.strip()

    raw = open(a.input, "rb").read()
    if raw.startswith(b"\xef\xbb\xbf"):
        fail("repository.json starts with a UTF-8 BOM, which SKIF's parser may reject; fix the file first")
    try:
        text = raw.decode("utf-8")
        data = json.loads(text)
        versions = data["Main"]["Versions"]
        known_channels = [b["Name"] for b in data["Main"]["Branches"]]
    except (UnicodeDecodeError, ValueError, KeyError, TypeError) as e:
        fail(f"Current repository.json is not in the expected format: {e}")
    nl = "\r\n" if "\r\n" in text else "\n"

    expected = copy.deepcopy(data)
    changes = []
    original_text = text

    unknown = [c for c in channels if c not in known_channels]
    undefined = [c for c in unknown if c not in definitions]
    if undefined:
        fail(f"Unknown channel(s) {undefined}; repository.json defines {known_channels}")
    # In the order they were defined, so the channel list in SKIF does not depend on which is published first
    for name in [n for n in definitions if n in unknown]:
        # ---- New channel: append it to "Main" -> "Branches" -----------------
        new_branch = {"Name": name, "Description": definitions[name]}
        expected["Main"]["Branches"].append(new_branch)
        vpos = text.find('"Versions"')
        bm = re.search(r'"Branches"\s*:\s*\[', text)
        if not bm or bm.start() > vpos:
            fail('Could not find the "Branches" list of "Main"')
        om = re.compile(r'(\r?\n)([ \t]*)\{(\r?\n)([ \t]*)"').search(text, bm.end(), vpos)
        cm = re.compile(r'\}\s*\]').search(text, bm.end(), vpos)
        if not om or not cm:
            fail('Could not find the channels in the "Branches" list of "Main"')
        b_outer, b_inner = om.group(2), om.group(4)
        b_lines = [f"{b_inner}{jstr(k)}: {jstr(v)}" for k, v in new_branch.items()]
        b_block = f",{nl}{b_outer}{{{nl}" + f",{nl}".join(b_lines) + f"{nl}{b_outer}}}"
        text = text[:cm.start() + 1] + b_block + text[cm.start() + 1:]
        changes.append(f"New channel **{new_branch['Name']}** ({new_branch['Description']})")

    matches = [i for i, v in enumerate(versions) if v.get("Name") == version]
    if len(matches) > 1:
        fail(f"{version} is listed {len(matches)} times in repository.json; fix that by hand first")

    if not matches:
        # ---- New version: insert at the top of "Versions" -------------------
        if not a.notes_file:
            fail(f"No release notes for {version}: the release has no ReleaseNotes.txt because SpecialK's "
                 f"CHANGELOG.txt had no section for {version} when it was built. Add the section and rebuild.")
        notes = open(a.notes_file, "rb").read().decode("utf-8-sig").replace("\r\n", "\n").replace("\r", "\n").rstrip()
        if not notes.strip():
            fail("The release notes file is empty")

        for c in channels:
            i, top = top_of(versions, c)
            if top and version_key(version) < version_key(top["Name"]):
                fail(f"{c} currently offers {top['Name']}; publishing {version} there would offer users an older version")
            changes.append(f"{c}: {top['Name'] if top else '(none)'} → **{version}**")

        entry = {
            "Name": version,
            "Description": a.description,
            "Branches": channels,
            "ReleaseNotes": notes,
            "Installer": a.installer_url,
            "SHA256": sha,
        }
        expected["Main"]["Versions"].insert(0, entry)

        m = re.search(r'"Versions"\s*:\s*\[(\r?\n)([ \t]*)\{(\r?\n)([ \t]*)"', text)
        if not m:
            fail('Could not find the start of the "Versions" list')
        outer, inner = m.group(2), m.group(4)
        lines = [f'{inner}{jstr(k)}: {branches_inline(v) if k == "Branches" else jstr(v)}' for k, v in entry.items()]
        block = f"{outer}{{{nl}" + f",{nl}".join(lines) + f"{nl}{outer}}},{nl}"
        pos = m.start(2)
        new_text = text[:pos] + block + text[pos:]
        action = f"Added **{version}** to {', '.join(channels)}"

    else:
        # ---- Existing version: add channels to it ---------------------------
        idx = matches[0]
        cur = versions[idx]
        if cur.get("Installer") != a.installer_url:
            fail(f"{version} is already listed with a different installer URL ({cur.get('Installer')})")
        if cur.get("SHA256") and cur["SHA256"].lower() != sha:
            fail(f"{version} is already listed with a different SHA256; refusing to swap the installer of a published version")

        add = [c for c in channels if c not in cur.get("Branches", [])]
        if not add:
            print(f"{version} is already published to {', '.join(channels)}; nothing to do.")
            if a.summary:
                open(a.summary, "w", encoding="utf-8").write(
                    f"### repository.json\n\n{version} is already published to {', '.join(channels)}. Nothing changed.\n")
            if a.github_output:
                open(a.github_output, "a").write("changed=false\n")
            return

        for c in add:
            i, top = top_of(versions, c, skip_index=idx)
            if top is not None and i < idx:
                fail(f"{c} would keep offering {top['Name']}, which is listed above {version}; SKIF uses the top-most entry of a channel")
            if top and version_key(version) < version_key(top["Name"]):
                fail(f"{c} currently offers {top['Name']}; adding {version} would offer users an older version")
            changes.append(f"{c}: {top['Name'] if top else '(none)'} → **{version}**")

        new_channels = order_channels(set(cur.get("Branches", [])) | set(add))
        expected["Main"]["Versions"][idx]["Branches"] = new_channels

        # Locate this entry's text: its "Name" line, then its own "Branches" array
        name_re = re.compile(r'"Name"\s*:\s*' + re.escape(jstr(version)) + r'\s*[,}]')
        found = list(name_re.finditer(text))
        vstart = text.find('"Versions"')
        found = [f for f in found if f.start() > vstart]
        if len(found) != 1:
            fail(f"Could not uniquely locate {version} in the file text")
        start = found[0].start()
        nxt = re.compile(r'"Name"\s*:').search(text, found[0].end())
        end = nxt.start() if nxt else len(text)
        br = re.compile(r'"Branches"\s*:\s*\[[^\]]*\]').search(text, start, end)
        if not br:
            fail(f'Could not find the "Branches" list of {version}')
        new_text = text[:br.start()] + '"Branches": ' + branches_inline(new_channels) + text[br.end():]
        action = f"Added {', '.join(add)} to existing version **{version}**"

        if a.notes_file:
            notes = open(a.notes_file, "rb").read().decode("utf-8-sig").replace("\r\n", "\n").rstrip()
            if notes != cur.get("ReleaseNotes", "").rstrip():
                print(f"::warning::Release notes differ from those already listed for {version}; the listed notes are kept.")

    # ---- Verify, then write ------------------------------------------------
    try:
        result = json.loads(new_text)
    except ValueError as e:
        fail(f"Internal error: the edited file is not valid JSON ({e})")
    if result != expected:
        fail("Internal error: the edited file does not match the intended change")

    open(a.output, "wb").write(new_text.encode("utf-8"))

    diff = "".join(difflib.unified_diff(
        original_text.replace("\r\n", "\n").splitlines(True), new_text.replace("\r\n", "\n").splitlines(True),
        "repository.json (current)", "repository.json (new)", n=2))
    if a.summary:
        with open(a.summary, "w", encoding="utf-8") as f:
            f.write(f"### repository.json\n\n{action}.\n\n")
            f.write("\n".join(f"- {c}" for c in changes) + "\n\n")
            f.write("```diff\n" + diff + "\n```\n")
    if a.github_output:
        open(a.github_output, "a").write("changed=true\n")
    print(action.replace("**", ""))
    print(diff)


if __name__ == "__main__":
    main()
