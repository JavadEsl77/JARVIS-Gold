# WinUI 3 XAML Island feasibility prototype

This executable is isolated from the production widget. It keeps one native
top-level Win32 HWND, attaches the existing premultiplied-alpha
DirectComposition pattern to that HWND, and hosts WinUI 3 through
`DesktopWindowXamlSource` as a child.

Build with Visual Studio 2022 MSBuild:

```powershell
msbuild JarvisWinUI3Island.sln /restore /m /p:Configuration=Release /p:Platform=x64
```

Runtime evidence is written to `%TEMP%\JarvisGold-WinUI3-Prototype.log`.
This prototype is not a production migration.
