# OneKnob Saturator

Needs: CMake 3.22+, Node 18+, Git, and Visual Studio 2022 (C++ desktop workload) or Xcode.

Run from this folder:

    git clone --depth 1 --branch 8.0.8 https://github.com/juce-framework/JUCE.git

Windows only, once (PowerShell), installs the WebView2 SDK:

    Register-PackageSource -ProviderName NuGet -Name nugetRepository -Location https://www.nuget.org/api/v2
    Install-Package Microsoft.Web.WebView2 -Scope CurrentUser -RequiredVersion 1.0.1901.177 -Source nugetRepository

Build (UI first, again after every UI change):

    cd ui
    npm install
    npm run build
    cd ..
    cmake -B build
    cmake --build build --config Release

Install: copy `build/OneKnob_artefacts/Release/VST3/OneKnob Saturator.vst3`
to `C:\Program Files\Common Files\VST3` (Mac: `~/Library/Audio/Plug-Ins/VST3`).

In FL Studio: Options > Manage plugins > Find installed plugins,
then add it to a mixer insert slot.
