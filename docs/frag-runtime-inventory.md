# FRAG 5.8.1 — Inventaris awal runtime

Sumber: `dump.cs` FRAG, MD5 `aa4cd568a5184925f47012c7685e2670`, dan binary yang menurut pengguna berasal dari instalasi yang sama. Semua nama, field, RVA dan signature di bawah adalah fakta dump, **bukan perilaku yang sudah diverifikasi di perangkat**. Offset field adalah layout dump arm64, bukan pointer yang boleh disimpan begitu saja.

| Tujuan | Kelas dan anggota | Dump baris | Informasi | Status |
|---|---|---:|---|---|
| Battle | `GameplayManager.teams`, `localTeamPlayer`, `localPlayerSide`, `controlledPlayer` | 111426–111490 | Field 0xA0, 0xD8, 0xF8, 0x1E0 | Kandidat; belum dibaca saat runtime |
| Team | `GameplayManager.get_LocalPlayerTeam()` | 111783 | `public Team get_LocalPlayerTeam()`, RVA 0x3B2C53C | Belum diuji; bisa null di luar battle |
| Lawan | `GameplayManager.get_opposingPlayerTeam()` | 111789 | `public Team get_opposingPlayerTeam()`, RVA 0x3B2C5F0 | Jangan asumsikan cukup untuk semua mode |
| Match state | `GameplayManager.IsInBattle()` | 112126 | `public bool IsInBattle()`, RVA 0x3B3F02C | Perlu diuji pada transisi dan mode berbeda |
| Sumber entity | `Team.players`, `Team.units`, `Team.side` | 95912–95926 | Field 0x50, 0x60, 0x88 | `List<T>` dikelola IL2CPP; konten dapat berubah |
| Local | `Player.isControlledByLocalHuman` | 93982 | Field bool 0x771 | Belum terbukti mengidentifikasi semua konteks kontrol |
| Local | `Player.get_isLocalHumanOrWillBeSoon()` | 94033 | `public bool get_isLocalHumanOrWillBeSoon()`, RVA 0x3A18A4C | Namanya mencakup transisi, bukan hanya local sekarang |
| Tim & HP | `Shootable.teamSide`, `team`, `get_HP()`, `get_MaxHP()` | 94774–94775, 94915, 94958 | Field 0x84 dan 0x88; getter RVA 0x3A1A53C / 0x3A1A5C8 | HP disimpan sebagai `ObscuredFloat`; jangan membacanya sebagai float mentah |
| Posisi | `Unit.head`, `Unit.hitboxBounds` | 97250–97257 | `Transform` field 0x2B0; `Bounds` field 0x280 | Object/null/lifetime dan titik render perlu divalidasi |
| Kamera | `CameraManager.mainCamera` | 105393 | `Camera` field 0xC0 | Belum dibuktikan sebagai kamera gameplay aktif di semua situasi |
| Proyeksi | `Camera.WorldToScreenPoint(Vector3 position)` | 770411 | `public Vector3 WorldToScreenPoint(Vector3 position)`, RVA 0x68ADE60 | Transformasi koordinat, orientasi, nilai depth dan ABI belum diverifikasi |
| Siklus match | `GameplayManager.ResetGameAtBattleEnd()`, `OnDestroy()` | 111917, 111845 | RVA 0x3B37F6C dan 0x3B34B5C | Bisa terjadi pergantian objek sebelum callback ini |
| Siklus pemain | `Player.Awake()`, `Update()`, `OnDestroy()`, `Die(Unit)` | 94044–94089 | RVA 0x3A18C44, 0x3A19538, 0x3A1AADC, 0x3A1B5C4 | Belum dipastikan urutan atau cakupan callback |

## Diagnostik tersedia

Menu **Misc → Status game** memeriksa nama mapping `libil2cpp.so` di `/proc/self/maps` proses yang memuat menu. Tidak membaca isi memori game, tidak memasang hook dan tidak mengidentifikasi package, versi, identitas binary atau battle. Status `terdeteksi` juga dapat terjadi di game Unity lain; status `belum terdeteksi` pada APK launcher berdiri sendiri wajar. `tidak dapat dibaca` berbeda dari tidak ditemukan. Update dibatasi sekali per detik saat halaman terbuka.

## Validasi perangkat berikutnya

1. Buka menu dari proses game, bukan hanya APK launcher; kirim status Misc pada menu utama dan saat pertandingan.
2. Verifikasi apakah proses yang memuat overlay merupakan proses game yang sama; hanya deteksi nama mapping belum membuktikannya.
3. Sebelum menampilkan data entity, validasi kapan instance manager dibuat/dihapus, peralihan match, kontrol karakter, spectator dan respawn, batas thread Unity, serta identitas binary runtime. Jangan menyimpan raw pointer antar-frame tanpa mekanisme lifecycle yang benar.
4. Uji daftar dan filter tim dengan beberapa mode; nilai HP, posisi dan visibility harus dibuktikan terpisah. Tidak ada ESP/aim aktif pada tahap ini.
