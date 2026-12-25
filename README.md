<h1 align=center><b>Bad Piggies Innovation</b></h1>

> [!IMPORTANT]
> This project is made with a *very* major help of LLMs (GitHub Copilot)

<p align=center border-left=15px><img src="screenhot/Screenshot_2026-12-25-21-10-36-608_com.Innovation.BadPiggiesHD.jpg" alt="build says HI!"></p><p align=center border-left=15px><img src="screenhot/Screenshot_2026-12-25-21-10-42-648_com.Innovation.BadPiggiesHD.jpg" alt="version"></p>

after an years...
2.3.6 to 2.4.3379!

This source code may be built into a native `.so` library.

When modifying an APK you own or are authorized to test, open the `.dex`
code and find the activity at `com/unity3d/player/UnityPlayerActivity`.
The library is loaded from `onCreate` like this:

```smali
.method protected onCreate(Landroid/os/Bundle;)V
    .registers 4

    const-string v0, "LibraryName"
    invoke-static {v0}, Ljava/lang/System;->loadLibrary(Ljava/lang/String;)V

... many line
```

Replace `"LibraryName"` with the name of the `.so` file without the `lib`
prefix or `.so` suffix. After changing and rebuilding the APK:

1. Replace the `.dex` file.
2. Add matching native library under the APK ABI directory.
3. Build the APK.
4. Sign it with a valid key.

These are different APK and Android ABI versions. Test only compatible
versions and keep backups of the original APK.

### Where does the `.so` file go?

With the default `ndk-build` output, the compiled library is typically in
`libs/<ABI>/libLibraryName.so`. Put it in the matching ABI folder when
packaging the APK:

```text
lib/arm64-v8a/libLibraryName.so
lib/armeabi-v7a/libLibraryName.so
```

The APK contains `lib/`, while `ndk-build` commonly outputs to `libs/`.
Include only the ABI versions you build and need to support. The
`LibraryName` in `System.loadLibrary("LibraryName")` must match the name
between the `lib` prefix and `.so` suffix.

<p align="center"><sub>when IOS ipa?</sub></p>
<p align="center"><sub>yh i dont know english. i hate ai .-. </sub></p>
