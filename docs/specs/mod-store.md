# The mod store

The mods of [gtmods.site](https://gtmods.site) for this game, in the game: looked through as cards with pictures, searched, installed,
and followed for newer versions. R-Spec Menu > Setup > Mod store, or Settings > Mods > Mod store.

## Parts

| File | What |
| --- | --- |
| `src/gt4r/store/catalog.*` | the site's answers read and checked, kinds, search, order, which version is newer |
| `src/gt4r/store/records.*` | which mod of the site a mods folder came from |
| `src/gt4r/store/http*.cpp` | HTTPS: libcurl (Linux, macOS), WinHTTP (Windows), CFNetwork (iOS), HttpsURLConnection (Android, `GT4Activity`) |
| `src/gt4r/store/worker.*`, `store.*` | the threads; list, pages, pictures, downloads, installs |
| `src/gt4r/app/mod_store.*` | the one store the app has, what is installed, the word that there are updates |
| `src/gt4r/app/screen_store.cpp` | the page |
| `projects/rspec`, page `store` | the cards on the game's own menus (`rspec-menu-pages.md`) |

## What the site is asked

| Request | For |
| --- | --- |
| `GET /api/v1/store/gt4r` | the whole list in one answer: `{"mods":[...]}` with author, number of pictures and upload time |
| `GET /api/v1/mods?game=gt4r&before=...` | the same list 50 at a time, when the site answers 404 to the first (it has no authors) |
| `GET /api/v1/mods/gt4r/<slug>` | a mod's description, changes, license and author |
| `GET /api/v1/versions/<id>/thumbnail`, `/screenshot?picture=1..5` | pictures |
| `GET /api/v1/versions/<id>/download` | the ZIP |

The site is never told what is installed: the whole list is taken and compared here. It is kept in the data folder
(`mod-store-list.json`). Opening the page asks again. At the game's start it is asked only when a mod from the store is installed,
`[store] update_check` is not `off`, and the kept list is over 12 hours old.

Mods of another game, and entries with an odd slug, size, id or checksum, are left out.

`GT4R_STORE_URL` asks another address (https, or http on 127.0.0.1 for tests).

## Safety

- HTTPS only, redirects too. The certificate is always checked, against the system's own list.
- A download goes to `mods-download/<slug>.zip` in the data folder, never into memory. Free space for twice its size is checked first.
- The size and SHA-256 must be the list's. A connection that breaks is taken up where it broke, up to four times without getting on.
- Then the game's own ZIP install (`vfs/mod_archive.h`): paths that lead out of the folder are refused, everything is unpacked
  beside the mods folder, and only a whole mod moves in. The old version stays until then, and comes back when the move fails.
- Cancelling works at every step until the move. What is left of a download is deleted, also at the next start after a crash.
- An install waits while a race is on: only a page of the R-Spec Menu or the store lets it go on.
- Pictures: at most 12 MB as a file and 4200 pixels a side; a damaged one is shown as "No picture". 90 small and 4 large ones
  are kept as textures.

The site gives one download at a time to an address (429 otherwise): the store has a queue, waits 40 seconds, then says so.

## Updates

Each folder the store installs gets a small file, `.gtmods-store.json`: the site's slug, version number (its id), version name and
checksum, and the version the folder's own `mod.ini` had. It goes away with the folder.

- An update is a version on the site with a higher id and another checksum, whose name is not an older version's.
- A folder without the file was installed by hand: it is listed as such, and no version is guessed for it. So is one whose `mod.ini` has
  another version than at the install (it was changed by hand).
- Installing over a folder that did not come from the same mod asks first.
- When a new version's folder has another name, the old folder is removed after the new one is in.
- Nothing is ever downloaded or updated without the player's choice. The notice is the store's tile in the R-Spec Menu, which reads
  "Mod store: 2 updates", and the row in Settings > Mods.

## Checks

`tests/test_mod_store.cpp` (answers, versions, records, and whole installs from a server of the test's own: updates, broken and damaged
downloads, cancel, offline) and `tests/test_rspec_page.cpp` (the page's script). By hand: `--screen store`, with `GT4R_STORE_URL`.

Only the Linux part has been run. Windows, macOS, iOS and Android are written but not built or tried yet.
