# Inventaris dump dan batas verifikasi

`dump.cs`: 1.007.058 baris; seluruh 51 potongan (50 × 20.000, terakhir 7.058) dipindai secara mekanis. Lima pencarian kata kunci menghasilkan 3.753, 61, 1.777, 634, dan 557 kecocokan. `dump.cs` mengandung dua byte NUL, sehingga pencarian dilakukan dengan `grep -a`.

`dump-inventory.tsv` adalah inventaris heuristik, bukan daftar fitur yang sudah diverifikasi: 26.721 baris kandidat dalam 5.502 pasangan assembly/kelas; banyak entri hanyalah field, properti, overload, kode pustaka, atau metode abstrak. Kolom RVA hanya perkiraan hasil ekstraksi dan harus diperiksa lagi pada dump sebelum digunakan. Nomor baris menunjuk signature/field. Field berupa offset instance, bukan RVA; tidak boleh diperlakukan sebagai alamat global.

| Fitur | Kelas | Signature | RVA | Teknik | Baris |
|---|---|---|---|---|---:|
| Jump Limit 9999 | CharacterMotorAbilities | public int get_JumpLimit() | 0x1F49A80 | patch arm64, restore | 11522 |
| No Lower Collision | CharacterMotorAbilities | public bool get_NoLowerCollision() | 0x1F4BFDC | patch arm64, restore | 11534 |
| No Corner Collision | CharacterMotorAbilities | public bool get_NoCornerCollision() | 0x1F4BBE8 | patch arm64, restore | 11537 |
| Speed multiplier | CharacterMotorAbilities | public float get_SpeedMultiplier() | 0x1F4CEFC | hook / bypass | 11498 |
| Gravity | CharacterMotorAbilities | public float get_Gravity() | 0x1F4CF0C | hook / bypass | 11509 |
| Jump height | CharacterMotorAbilities | public float get_JumpHeight() | 0x1F48694 | hook / bypass | 11516 |
| Lane duration | CharacterMotorAbilities | public float get_LaneChangeDuration() | 0x1F493E4 | hook / bypass | 11528 |
| Air jump height | CharacterMotorAbilities | public float get_AirJumpHeight() | 0x1F48928 | hook / bypass | 11519 |
| Dive speed | CharacterMotorAbilities | public float get_DiveSpeed() | 0x1F48E60 | hook / bypass | 11540 |
| Roll duration | CharacterMotorAbilities | public float get_RollDuration() | 0x1F4CF1C | hook / bypass | 11543 |
| Available run coins | RunSessionData | public int get_AvailableCoinsForUse() | 0x1FBD3B8 | hook / bypass | 58937 |
| Available run keys | RunSessionData | public int get_AvailableKeysForUse() | 0x1FBD3AC | hook / bypass | 58934 |

Belum diverifikasi: kesesuaian dump terhadap binary game sebenarnya, keamanan panjang prologue dan alias RVA, ABI saat runtime, efek fitur, dan perpindahan scene. Repo tidak menyertakan libil2cpp.so target. Jangan menggunakan offset ini pada build lain.

## Sepuluh kandidat tambahan (bukan fitur yang sudah bekerja)

Semua pada `CharacterMotorAbilities`, kecuali disebut lain. Teknik float yang diusulkan adalah hook dengan bypass ke original; perilaku dan lokasi panggilan perlu diuji. Nilai di bawah adalah signature, bukan janji bahwa mengubahnya akan menghasilkan efek yang diinginkan.

| Kandidat | Metode | RVA | Baris | Teknik usulan |
|---|---|---|---:|---|
| Air jump height | float get_AirJumpHeight() | 0x1F48928 | 11519 | hook float, diimplementasikan |
| Collider height | float get_ColliderHeight() | 0x1F4A9E0 | 11531 | hook float |
| Dive speed | float get_DiveSpeed() | 0x1F48E60 | 11540 | hook float, diimplementasikan |
| Roll duration | float get_RollDuration() | 0x1F4CF1C | 11543 | hook float, diimplementasikan |
| Minimum speed | float get_MinSpeed() | 0x1F4CBD0 | 11467 | hook float |
| Maximum speed | float get_MaxSpeed() | 0x1F4CEEC | 11484 | hook float |
| Ability minimum speed | float get_MinSpeedAbilities() | 0x1F4CBE0 | 11476 | hook float |
| Ability maximum speed | float get_MaxSpeedAbilities() | 0x1F4CD64 | 11490 | hook float |
| Lower collision flag | bool get_NoLowerCollision() | 0x1F4BFDC | 11534 | patch, diimplementasikan |
| Corner collision flag | bool get_NoCornerCollision() | 0x1F4BBE8 | 11537 | patch, diimplementasikan |

Baris kandidat float harus diverifikasi ulang sebelum implementasi; lima kandidat tambahan (air jump height, dive speed, roll duration, dan kedua collision flag) kini diimplementasikan. `UserSettings.getSoftCurrencyAmount` dan dua RVA contoh `0xCB77D8` / `0x1F30D2C` tidak ditemukan di dump ini. Override getter economy yang diimplementasikan hanya untuk run, bukan mutasi saldo tersimpan. Fitur power-up, game flow, kosmetik, misi, dan lead lainnya belum diimplementasikan. Getter `ReviveStateContext.get_CanRevive()` ada, tetapi memaksakannya berisiko memintas penyiapan state revive, sehingga tidak digunakan.

## Build dan QA

Workflow menggunakan AGP 3.5.4: Gradle 5.4.1/JDK 8 untuk build dan JDK 17 untuk Android SDK manager. Draft PR #2 menjalankan CI. Run [50095305212](https://github.com/axellpemula/Mod-Void/actions/runs/50095305212) gagal pada `:app:compileDebugJavaWithJavac`, setelah pemasangan SDK/NDK berhasil. `compileSdkVersion 29` yang ada di proyek tidak menyediakan API 30 yang digunakan `MainActivity.java` dan `ImGuiGLSurfaceView.java` (`WindowInsets.Type`, `Window.setDecorFitsSystemWindows`). Batas instruksi hanya mengizinkan edit `ndkVersion` pada `app/build.gradle`; menaikkan compile SDK akan melanggar batas itu. Tidak ada artifact atau ukuran APK untuk run ini.

`git diff --check` dijalankan. Belum ada pengujian perangkat untuk toggle ON/OFF, perpindahan scene, tata letak, atau efek dan keamanan hook. Getter coin/key hanya mengubah nilai yang dibaca, bukan saldo permanen. Jika build kelak berhasil, artifact tersedia di halaman run tab Actions dengan nama `Mod-Void-debug-<run_number>`.
