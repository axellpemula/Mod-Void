# FRAG 5.8.1 — Kandidat dan rencana bertahap

Status: fondasi awal telah disiapkan; belum ada fitur gameplay FRAG yang diimplementasikan atau diuji. Target yang diberikan pengguna: `com.ohbibi.fps`, versi 5.8.1, arm64, slug lisensi `frag`, versi lisensi `1.0.0`. Dump MD5 `aa4cd568a5184925f47012c7685e2670`; kecocokannya dengan binary game belum diverifikasi. Hook dan kontrol gameplay Subway telah dihapus dari kode native; dokumen inventaris Subway lama adalah arsip dan bukan referensi FRAG.

## Pemeriksaan binary awal

Pengguna menyatakan binary dan dump berasal dari instalasi FRAG 5.8.1 yang sama. Binary ELF64 AArch64 memiliki MD5 `b00d64e88c28bb8182079d06b4fcb61e` dan GNU Build ID `3069d2b83a47f71dd49a1d3e05d3143151e5bdb4`. Tiga sampel RVA dump jatuh pada segmen executable dan pemetaan file offset-nya cocok: `Unit.get_WalkSpeed` (0x3A4223C / 0x3A3E23C), `Weapon.GetFireRate` (0x3A5E9CC / 0x3A5A9CC), `Ability.CooldownDuration` (0x3888678 / 0x3884678). Ini mendukung kecocokan layout, bukan bukti identitas fungsi, versi runtime atau keamanan hook. Binary tidak dimasukkan ke repo.

## Kandidat tambahan dari dump

| Kelompok | Kandidat | Bukti di dump | Batas pengetahuan |
|---|---|---|---|
| ESP | Box, garis, nama, jarak, indikator musuh | `Team.players`, `Team.units`, `Team.side` sekitar baris 95900; `Unit.head`, `Unit.hitboxBounds` sekitar 97241; `Unit.IsVisibleByCamera` baris 97878; Unity `Camera.WorldToScreenPoint` | Keberadaan data bukan bukti bahwa semua entity tersedia atau valid di setiap mode; perlu uji lifecycle, team, kamera dan thread. |
| ESP | Health bar, indikator visible | `HUDManager.UnitInfos`, `LifebarHolder`, `Unit.IsVisibleByPlayer` | Perlu mencari sumber HP aktual dan menguji sinkronisasinya; visibility bukan otomatis line of sight. |
| Aim | Pilih target terdekat, FOV aim, smoothing, target kepala | `TargetLockingAbility.CheckMyFOV` baris 811xx, `Unit.head`, `Unit.aimingTarget` | Kelas target-lock adalah ability game tertentu, bukan bukti aimbot universal. Input dan validitas target perlu diuji. |
| Unlock | Preview karakter/skin dan pemeriksaan lokal | `UnitModel.unlocked`, `User.IsSkinUnlocked` dua overload sekitar baris 39959 | Getter UI saja tidak membuktikan kepemilikan, pemakaian di pertandingan, atau permanensi di server. |
| Unlock | Augment, skin dan karakter | `User.UnlockAllAugments`, `UnitModel.availableSkindIDs`, `User.GetAllUnits` | Metode mungkin memerlukan state/izin yang tidak terlihat dari dump. Tidak menjamin bisa dipakai atau tersimpan. |
| Protection | Pemeriksaan shader dan anticheat | `ShaderAntiCheat` baris 24326; `AntiCheat` baris 131619 | Hanya bukti kelas ada, bukan bukti aktif atau cara melewatinya. Tidak ada klaim aman atau anti-ban. |
| Player/Weapon | Speed, fast respawn, reload, ammo, fire rate, range | `Unit.get_WalkSpeed`, `Unit.GetRespawnDelay`, `Weapon.GetReloadTime`, `Weapon.GetMaxAmmo`, `Weapon.GetFireRate`, `Weapon.GetRangeMultiplicator` | Dapat berlaku untuk AI/lawan juga jika pemilihan instance salah; hasil server belum diketahui. |
| Ability | Cooldown dan durasi | `Ability.CooldownDuration`, `Ability.GetDuration` | Perlu memilih pemain lokal dan menguji jenis ability. |
| Game flow | God mode, fly, unlimited time, one shot | `CheatsShortcuts.ToggleGodMode`, `ToggleFlyMode`, `ToggleUnlimitedTime`, `ToggleOneShotKill` | Shortcut mungkin tidak aktif pada build rilis atau hanya berlaku pada mode tertentu. |
| Visual | FOV | `CameraPreset.get_FieldOfView` | Harus membedakan kamera gameplay dari UI/efek. |

## Tahapan dan gerbang selesai

1. **Fondasi dan identitas build.** Hook dan kontrol Subway telah dihapus; UI Void Mod dipertahankan dan lisensi dikonfigurasi `frag`/`1.0.0`. Sampel pemetaan binary diperiksa seperti di atas. Build Android sukses dan pengguna mengonfirmasi login FRAG berhasil. Identitas fungsi runtime masih perlu divalidasi sebelum RVA dipakai.
2. **Pemetaan runtime.** Inventaris awal ada di `docs/frag-runtime-inventory.md`. Diagnostik status library tersedia di menu Misc tanpa hook; ini belum memetakan entity runtime. Tahap selesai setelah tervalidasi di perangkat dan aman saat spawn, mati dan keluar match.
3. **ESP.** Mulai dengan box/garis dan filter tim; lanjut nama, jarak, HP dan indikator visibility jika sumbernya terbukti. Uji rotasi layar, resolusi, objek hilang dan perubahan match; matikan dengan toggle.
4. **Aim.** Setelah daftar entity valid, uji pemilihan target, radius/FOV, smoothing dan pilihan titik target. Periksa agar tidak menargetkan tim, objek mati atau target invalid; toggle off harus mengembalikan input normal.
5. **Player/Weapon/Ability.** Tambahkan fitur terpilih satu per satu, khusus pemain lokal, reversible dan diuji in-game. Bedakan efek visual dari perilaku server; jangan menganggap shortcut debug berfungsi.
6. **Unlock.** Telusuri dahulu ownership dan penggunaan karakter/skin/augment. Uji preview lokal terpisah dari penggunaan in-game dan persistensi server. Jangan menjanjikan unlock permanen hanya berdasarkan getter.
7. **Validasi dan rilis.** Uji tiap toggle dua arah, kombinasi, perubahan karakter/match, UI, lisensi dan build arm64; catat mana yang berhasil, terbatas atau belum diuji. PR #3 sudah di-merge sebelum fondasi FRAG ini; commit FRAG berikutnya belum termasuk dalam PR tersebut.

## Bypass

Pengguna meminta bypass anticheat. Keberadaan kelas anticheat tidak membuktikan bahwa sebuah bypass tersedia atau aman; belum ada bypass yang dibuat. Jangan menjanjikan anti-ban; server dan kebijakan game berada di luar kendali klien.
