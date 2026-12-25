# Cinema's sources in MediaPlayer

Owner decision, 2026-12-25: Cinema is not a separate app. Its online sources become part of MediaPlayer, so people have one player and one place to look.

`cinema/` is Cinema 1.6.8 by Andrea Bernardi (atomozero), MIT, https://github.com/atomozero/Cinema. Keep its `LICENSE` and credit. It is blocked from building: its `CMakeLists.txt`, `Makefile` and `pack-kpac.sh` all stop with an error.

MediaPlayer itself is still in Kanso OS, `src/kanso/apps/mediaplayer`. It moves to this folder in step two, after R4. Its build macro compiles every C and C++ file below its folder, so it has to skip `cinema/` from the first commit:

```cmake
kanso_port_program(MediaPlayer
	PACKAGE_NET yes
	EXCLUDE "cinema/.*"
	LIBS kanso_tracker_so kanso_translation_so)
```

Its `CMakeLists.txt` also adds every subfolder to the include path; leave `cinema/` out of that list too. Then move files out of `cinema/` one at a time as they are ported.

## What to take

| Part | Files in `cinema/` | Use in MediaPlayer |
|---|---|---|
| Finding and opening videos | `helper/cinema-helper.py`, `src/Helper.*`, `src/Provider.*`, `src/Json.*`, `src/Process.*` | The backend. It runs yt-dlp and returns search results and stream addresses |
| Streaming | `src/ChunkedHttp.*`, `src/LiveAddress.*`, `src/PreOpen.*` | Only if MediaPlayer's own network playback is not enough |
| Live TV lists | `src/TvLists.*` | M3U channels as playlists |
| Subtitles | `src/Subtitles.*` | Compare with MediaPlayer's own first |
| Search window | `src/VideoGrid.*`, `src/DetailView.*`, `src/Pictures.*` | A source browser that adds to the playlist |

Leave behind Cinema's player (`src/Player*`) and its main window. MediaPlayer has both.

## Where it connects

MediaPlayer already plays addresses: `playlist/UrlPlaylistItem` and `NetworkStreamWin`. Start small: paste or search for a YouTube video, let the helper turn it into a stream address, and add that as a `UrlPlaylistItem`. The other sources (Internet Archive, PeerTube, live TV, podcasts, home media servers, torrents) come after that works.

## What has to change

- **WebPositive is not on Kanso.** Cinema opens it to sign in to YouTube and reads its cookie file: `WEBPOSITIVE_COOKIES` and the code around it in `cinema-helper.py`, plus the sign-in part of `SettingsWindow.cpp`. Remove it. Search and playback do not need an account.
- If sign-in is wanted later, use Iceweasel or Chrome. They run in a sandbox, so do not read their cookie files behind the user's back: ask, and go through a permission the system grants.
- `CinemaWindow.cpp` starts `application/x-vnd.Haiku-Terminal` to install missing tools. On Kanso those tools are package requirements.
- The helper needs python3, yt-dlp and curl, ffmpeg for YouTube above 360p, and aria2c for torrents. yt-dlp stops working whenever YouTube changes, so it must be able to update without a new system image.
- `src/PlayerLive.cpp` uses FFmpeg fields that newer versions removed (`nb_index_entries`). It builds with Kanso's FFmpeg 4.4.4 only.

## What Kanso already has

| Piece | Where | Use |
|---|---|---|
| curl and libcurl | In the system image | Searches, pictures, downloads. Prefer libcurl over starting `curl` |
| python3 | In the system image | Runs the helper |
| Chromium | Building on the PC, not landed yet (2026-12-25) | Sign-in pages, if sign-in is added. Not needed to play a video |
| Qt web engine | Building on the PC, not landed yet (2026-12-25) | Web views in Qt apps. MediaPlayer is a native app, so open a browser for sign-in instead of linking Qt |
| yt-dlp, aria2c, the `ffmpeg` command | Not in the image | Packages MediaPlayer would require |

Play videos through MediaPlayer's own engine, not a web page inside the window. That keeps it native, light and working offline for local files.

## The store

The `cinema` package is still in the store catalog. The owner removes it, best done when MediaPlayer can play YouTube.
