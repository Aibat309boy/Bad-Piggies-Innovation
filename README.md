<h1 align=center><b>Bad Piggies Piggies Innovation</b></h1>

<p align=center border-left=15px><img src="screenhot/Screenshot_2026-12-25-21-10-36-608_com.Innovation.BadPiggiesHD.jpg" alt="BPLE"></p><p align=center border-left=15px><img src="screenhot/Screenshot_2026-12-25-21-10-42-648_com.Innovation.BadPiggiesHD.jpg" alt="BPLE"></p>

after an years...
2.3.6 to 2.4.3379!

maybe this soruce code can build `.so` 

when open apk they go edit `.dex` what looks path `com > unity3d > player > UnityPlayerActivity` this.

``
.method protected onCreate(Landroid/os/Bundle;)V <-- here where `onCreate`
    .registers 4

    const-string v0, `"Here Name from .so"`

    invoke-static {v0}, Ljava/lang/System;->loadLibrary(Ljava/lang/String;)V
``

save `.dex` they sign apk so many version bad piggies...

enjoy my english is bad .-.