# WickedGram Desktop

WickedGram is an unofficial fork of [Telegram Desktop](https://github.com/telegramdesktop/tdesktop) for Windows that adds privacy, archiving and convenience features. It uses the official [Telegram API](https://core.telegram.org) and the [MTProto](https://core.telegram.org/mtproto) protocol. It is not affiliated with Telegram.

The source code is published under GPLv3 with OpenSSL exception, the license is available [here](LICENSE).

## Download

Builds are published on the [Releases page](https://github.com/W1ckeddamn/WickedGram/releases). Every successful `dev` build becomes a `dev-build-*` prerelease, and installed dev builds update themselves through a signed WickedGram update feed, see [docs/wickedgram-updates.md](docs/wickedgram-updates.md). WickedGram never installs official Telegram updates.

The Windows zip is portable: it ships with a `TelegramForcePortable` folder, so WickedGram keeps its data in `tdata` next to `WickedGram.exe` instead of `%APPDATA%\Telegram Desktop`. To keep using an existing account from `%APPDATA%`, delete that folder before the first start, or move your old `tdata` next to the exe.

## Features

All features are off or conservative by default and are configured in **Settings → WickedGram Settings**. The interface is in Russian for Russian language packs and in English otherwise.

**Privacy**
- Ghost mode: hides your online status, read receipts (including forum topics and comments), story views and typing status. Every part can be toggled separately, a chat can be marked read automatically when you reply, and the mode has a quick switch in the main menu.
- Keeps messages others delete and earlier versions of edited messages in a local per-account archive. See them with "Edit history" in the message menu and "Deleted messages" in the chat menu.
- Bypass of content protection for copying, forwarding and saving media.
- Confirmation before outgoing calls.

**Streaming**
- Streamer mode that masks phone numbers, other accounts, chat names, avatars, previews and notification contents.

**Media**
- Media vault that saves downloaded incoming media to a folder, with per-chat-type filters, size limits, retention and protected chats.
- Synced lyrics from LRCLIB in the audio player.
- Faster parallel downloads and uploads.

**Interface**
- Fixed social media links and removal of tracking parameters.
- Zalgo and direction-override filtering, seconds in message time, weekday in date badges.
- Hiding the forward arrow and greeting sticker.
- Estimated registration date and original names in profiles.
- Up to 100 accounts.

**Other**
- Settings backup and restore as JSON.
- Optional local agent bridge API for automation, see [docs/ai_agent_bridge.md](docs/ai_agent_bridge.md).

The local archive and media vault are plain files in `tdata` and are not encrypted.

## Third-party

* Qt 6 ([LGPL](http://doc.qt.io/qt-6/lgpl.html)) slightly patched
* OpenSSL 3.2.1 ([Apache License 2.0](https://openssl-library.org/source/license/apache-license-2.0.txt))
* WebRTC ([New BSD License](https://github.com/desktop-app/tg_owt/blob/master/LICENSE))
* zlib ([zlib License](http://www.zlib.net/zlib_license.html))
* LZMA SDK 9.20 ([public domain](http://www.7-zip.org/sdk.html))
* liblzma ([public domain](http://tukaani.org/xz/))
* Google Breakpad ([License](https://chromium.googlesource.com/breakpad/breakpad/+/master/LICENSE))
* Google Crashpad ([Apache License 2.0](https://chromium.googlesource.com/crashpad/crashpad/+/master/LICENSE))
* GYP ([BSD License](https://github.com/bnoordhuis/gyp/blob/master/LICENSE))
* Ninja ([Apache License 2.0](https://github.com/ninja-build/ninja/blob/master/COPYING))
* OpenAL Soft ([LGPL](https://github.com/kcat/openal-soft/blob/master/COPYING))
* Opus codec ([BSD License](http://www.opus-codec.org/license/))
* FFmpeg ([LGPL](https://www.ffmpeg.org/legal.html))
* Guideline Support Library ([MIT License](https://github.com/Microsoft/GSL/blob/master/LICENSE))
* Range-v3 ([Boost License](https://github.com/ericniebler/range-v3/blob/master/LICENSE.txt))
* Open Sans font ([Apache License 2.0](http://www.apache.org/licenses/LICENSE-2.0.html))
* Vazirmatn font ([SIL Open Font License 1.1](https://github.com/rastikerdar/vazirmatn/blob/master/OFL.txt))
* Emoji alpha codes ([MIT License](https://github.com/emojione/emojione/blob/master/extras/alpha-codes/LICENSE.md))
* xxHash ([BSD License](https://github.com/Cyan4973/xxHash/blob/dev/LICENSE))
* QR Code generator ([MIT License](https://github.com/nayuki/QR-Code-generator#license))
* CMake ([New BSD License](https://github.com/Kitware/CMake/blob/master/Copyright.txt))
* Hunspell ([LGPL](https://github.com/hunspell/hunspell/blob/master/COPYING.LESSER))
* zxcvbn-c ([MIT License](https://github.com/tsyrogit/zxcvbn-c/blob/master/LICENSE.txt))
* twidget ([BSD 3-Clause License](https://github.com/TelegramMessenger/twidget/blob/main/LICENSE))
* litehtml ([BSD 3-Clause License](https://github.com/litehtml/litehtml/blob/master/LICENSE))
* Gumbo ([Apache License 2.0](https://github.com/google/gumbo-parser/blob/master/COPYING))
* Nova ([Mozilla Public License 2.0](https://github.com/trynova/nova/blob/main/LICENSE.md))
* FrequencyWords by Hermit Dave ([Creative Commons Attribution-ShareAlike 4.0](https://creativecommons.org/licenses/by-sa/4.0/))

## Build instructions

* [Windows (32-bit and 64-bit)](docs/building-win.md)
* [macOS](docs/building-mac.md)
* [GNU/Linux using Docker](docs/building-linux.md)

CI builds Windows x64 with `.github/workflows/build-and-release.yml`.
