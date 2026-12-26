# Code Editor and Terminal font

Fira Mono Regular, unmodified, bundled from the Pebble SDK Moddable assets.
Copyright 2012–2015 The Mozilla Foundation and Telefonica S.A.
Licensed under the SIL Open Font License 1.1; see OFL.txt.
Upstream: https://github.com/mozilla/Fira

Watch resources include printable ASCII at 12, 14 and 18 px, with verified
fixed advances of 7, 8 and 11 px respectively. Font handles are loaded lazily
and shared between Code Editor and Terminal. Each app remembers its font and
size. Wrapping, caret placement, prompt width and pagination use the selected
font metrics. Note Pad, keyboard and interface labels keep their original font.
