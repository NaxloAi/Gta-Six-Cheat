# Third-party notices

This is an independent, unofficial Story Mode plugin. It is not affiliated with Rockstar Games, Take-Two Interactive, ViceHook, or Kerosene's authors.

## Kerosene

The build-specific wallet/BuckMe research and safeguards in this project were informed by Kerosene's public implementation (`src/wallet.cpp`, `src/player.cpp`) and its published notes. Kerosene is by ACDevkit and contributors: <https://github.com/ACDevkit/Kerosene>. The Kerosene repository is MIT-licensed. This notice is included in recognition of that source; the MoneyMenu project is not an official Kerosene add-on and does not call Kerosene's internal functions.

MIT License

Copyright (c) 2026 ACDevkit and the Kerosene contributors (https://github.com/ACDevkit/Kerosene, https://kerosene.gg)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## ViceHook SDK

A copy of the ViceHook 0.9.0 SDK is bundled in `SDK/` from the public plugin-template repository (commit `4ec0dec6c5a23bd019f4ed287bcf43e2a0719465`). ViceHook is by Ethan Aldrich: <https://github.com/0x000NULL/vicehook>, MIT. Its license is included as `SDK/LICENSE-vicehook`.

The release installers also bundle the `ViceHook.dll` runtime from the official ViceHook `v0.9.0` Windows x64 release, solely as the MoneyMenu prerequisite. The installer installs it only when missing, or after explicit confirmation if an existing runtime is older or cannot be identified. The license is embedded in both installers, displayed in the installer’s About page, and included as a release asset; the source ZIP keeps `SDK/LICENSE-vicehook` unchanged.

`SDK/inc/natives.h` is derived from the GTA VI NativeDB / ScriptHook VI NativeDB, licensed under CC BY 4.0; the attribution license is included as `SDK/LICENSE-nativedb`. `SDK/NOTICE.md` records the SDK origin and the required notices.
