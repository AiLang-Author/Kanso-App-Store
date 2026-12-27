# SearXNG

A private web search service for this PC. It asks several search engines and
merges the answers. No account, no API key.

- Upstream: https://github.com/searxng/searxng, commit `83df62b` of 2026-12-23
- Licence: AGPL-3.0-or-later, file `COPYING`. The Python libraries keep their
  own licences, in their `.dist-info` folders in the unpacked program. Those of
  the C libraries are in its `licenses` folder.
- Store category: Internet-Networking; no Deskbar entry
- Status: works

## Build

```sh
App-Store-Scripts-Tools-Packager/kpac-port.sh Internet-Networking/searxng
```

It needs CMake, Ninja and Go on the build PC. The first build downloads
everything and takes several minutes; later ones use the cache.

The Python code comes from the wheels in `files/python-packages.txt`. The
compiled modules in the wheels are deleted and built again with the Kanso
compiler, from `files/sources.txt`. Both lists hold a SHA-256 for each file.

## Dependencies

`kanso_base >= 2026.4`, for Python 3.11, OpenSSL and zlib.

## Test

Run `searxng` in a Terminal. Then open `http://127.0.0.1:8888` in the browser
and search. Programs ask for `http://127.0.0.1:8888/search?format=json&q=words`.

## What does not work

- Wikipedia, Wikidata and OpenStreetMap as engines of their own: they want a
  contact address in each request, and none is set. Their pages still show up
  through the other engines.
- An engine sometimes refuses a request (a CAPTCHA). The others still answer.
- The search engines see the words and this PC's internet address.

## Notes

Kanso runs it as the system service `searxng` (`scripts/kanso-searxng` in Kanso
OS), under an account of its own. It listens on this PC only. The Assistant
and HaikuWebSearch use it.

A store package can put only commands on the disk, so `/usr/bin/searxng` holds
all the files itself. The first start of a version unpacks them (about 100 MB)
into the state folder: `/var/lib/searxng` for the service, `~/.cache/searxng`
for a user. The build checks the compiled modules before it packs them.

Kanso's Python has no zlib module. The package carries one, built from the
same Python release.

The modules are for Python 3.11. When Kanso moves to another Python, build
again with new lists.

`files/typer.py` stands in for the `typer` library. SearXNG imports it at
start, but only its command-line tools use it.

curl is built with `USE_LIBIDN2` off, so it does not convert internet addresses
with letters outside ASCII. The search engines have none. libxml2 and libxslt
are built with `--disable-shared` because they are linked into the lxml module.
