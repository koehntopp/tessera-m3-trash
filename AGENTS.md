# m3_trash: a plugin for Tessera

This repository is one plugin for Tessera, the ESP32 touch screens for Home Assistant. Its rules, its docs and its
tools live in the plugins repository: clone it beside this one, then read its AGENTS.md before you change anything.

```sh
git clone https://github.com/MaxGramser/tessera-plugins ../tessera-plugins
```

- The rules and the order to read the docs in: `../tessera-plugins/AGENTS.md`.
- Check the plugin, after every change: `python3 ../tessera-plugins/tools/check.py .` (must print `m3_trash: ok`).
- See what it draws on every kind of screen, after every change to its C++, its manifest or `preview.yaml`:
  `python3 ../tessera-plugins/tools/preview.py . --strict` (`--setup` once first; `../tessera-plugins/docs/PREVIEW.md`).
  The first build of each screen takes minutes. Read the findings it prints, `.preview/summary.json` and the pictures in
  `.preview/`, fix what it says, and run it again until it ends without a warning.
- Then make its picture on the Plugins page: `python3 ../tessera-plugins/tools/store_image.py .` writes `store.png`
  (`../tessera-plugins/docs/PUBLISHING.md`, "The picture on the Plugins page"). Look at it, commit it, and it reaches
  the app with your next release.

## What the app does with it

- The app asks a linked repository at most every hour, and a link to a repository with releases follows its newest
  **release**, not `main`: a push alone shows no update in Home Assistant. Publish one per version — a tag `v<version>`,
  titled as the changelog's heading, with the changelog's lines as its notes — and the screen's Plugins tab offers the
  update within the hour; one tap builds it and pushes it over Wi-Fi.
- The Plugins page's "In English only" badge ("Nur auf Englisch") is about the **README**, not `translations/`: the
  editor shows the README in its language and the badge when the plugin has none there. A language is complete when
  `translations/<lang>.json` holds every key the manifest and English hold **and** `README.<lang>.md` (and
  `CHANGELOG.<lang>.md`) exist, as `../tessera-plugins/docs/TRANSLATIONS.md` says.
- Keep `../tessera-plugins` current (`git pull`): the bench and its audit live there, and an old checkout reports
  warnings the current bench no longer makes — the core's own card bar (its capsule over the title and the back glyph)
  was one of them.
