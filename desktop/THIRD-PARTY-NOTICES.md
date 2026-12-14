# Third-party notices

The 2.1 native apps use Google LevelDB 1.23 (BSD-3-Clause), Google Snappy 1.2.1 (BSD-3-Clause), and nlohmann JSON 3.11.3 (MIT). CMake pins each dependency to a specific Git commit. Full licenses are included in the built apps as Native-Licenses.txt / native-licenses.txt.

The saved-group wire format and pending-deletion design was informed by [chrome-tab-group-cleaner](https://github.com/franzenzenhofer/chrome-tab-group-cleaner/tree/756969de087f7b235b74204e737a8b990bd30484), by Franz Enzenhofer (MIT). Its notice is retained in [engine/UPSTREAM-NOTICE.txt](engine/UPSTREAM-NOTICE.txt) and included in the generated native licenses. The native engine and selective backup/restore implementation are maintained here.

Windows bundles the Microsoft WebView2 SDK/loader under its NuGet package license. The WebView2 runtime is installed separately. macOS uses system WebKit.

The retired 2.0 macOS menu automation adapted Austin Spraggins' MIT-licensed Tab Sweep. That code remains in Git history; neither native host in 2.1 includes it. Its historical notice is retained below.

MIT License

Copyright (c) 2026 Austin Spraggins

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
