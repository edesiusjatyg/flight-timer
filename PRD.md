# PRD Flight Timer

Versi 4.0, 2 Desember 2026  
Target aplikasi lengkap untuk tugas kampus  
Deliverable aplikasi Windows portable dalam satu file distribusi .exe

## 1. Ringkasan produk

Flight Timer adalah aplikasi desktop Windows untuk satu pengguna yang menjalankan sesi fokus sebagai perjalanan pesawat virtual. Pengguna memilih rute penerbangan nyata, melihat durasinya, kemudian memulai sesi. Globe Bumi dan pesawat 3D dirender langsung dengan OpenGL untuk memperlihatkan progres waktu. Sesi yang ditutup otomatis dijeda dan dapat dilanjutkan saat aplikasi dibuka lagi. Riwayat serta statistik tersimpan di komputer pengguna.

Program, runtime, aset 3D, tekstur, font, dan katalog rute disertakan dalam file distribusi FlightTimer.exe. Semua fitur utama dapat digunakan offline sejak peluncuran pertama. Pengguna cukup menjalankan file tersebut pada Windows yang kompatibel.

Data yang berubah selama penggunaan disimpan otomatis sebagai file lokal di folder data aplikasi Windows. File distribusi executable memuat program dan aset, sedangkan file data menyimpan progres yang perlu diperbarui. Membawa executable saja ke komputer lain memulai profil lokal komputer tersebut. Pemindahan riwayat dilakukan melalui penyalinan/backup data lokal.

## 2. Keputusan terbaru pengguna

| Area | Keputusan |
| --- | --- |
| Bentuk aplikasi | Windows executable .exe |
| Pengguna | Satu pengguna lokal |
| Kemandirian | Aplikasi standalone, self-contained, dan tidak membutuhkan koneksi internet |
| Credits | Tampilan berisi nama dan NIM seluruh pembuat, dapat diakses pengguna |
| Koneksi luar | Seluruh fitur utama berjalan tanpa API eksternal |
| Teknologi grafis | Wajib ada penggunaan OpenGL langsung, diterapkan pada scene Bumi dan pesawat |
| Model 3D | Boleh memakai model yang sudah dibuat, minimal satu model 3D diimpor sebagai aset |
| Visual | Bumi dan pesawat 3D |
| Rute dan durasi | Rute yang dipilih menentukan durasi fokus berdasarkan penerbangan nyata |
| Penutupan aplikasi | Sesi otomatis paused |
| Target | Aplikasi lengkap siap dipakai untuk tugas kampus |
| Referensi tampilan | Desain Google Stitch pada presentasi, merupakan prototype visual |

Versi ini menggantikan PRD v3.0. Stack implementasi berubah menjadi C++ dan Qt dengan rendering OpenGL langsung. Rancangan memakai profil lokal langsung, file penyimpanan lokal, dan distribusi Windows. Kebutuhan login, autentikasi cloud, PostgreSQL/Xata, deployment Vercel, serta HTTP API dari versi sebelumnya dicabut dari scope implementasi aktif.

Deadline yang dicatat dalam interview sebelumnya adalah 2 Desember 2026. Prioritas implementasi adalah alur lengkap, penggunaan OpenGL yang dapat dibuktikan, persistensi, dan executable yang diuji pada Windows.

## 3. Stack dan arsitektur yang ditetapkan

Pilihan berikut menjadi baseline implementasi. Requirement pengguna adalah penggunaan OpenGL pada sebagian aplikasi. PRD ini menempatkannya pada seluruh scene penerbangan 3D agar implementasi dan bukti demonstrasinya jelas.

| Komponen | Pilihan |
| --- | --- |
| Bahasa | C++17 |
| Framework desktop | Qt 6, Qt Widgets |
| Scene 3D | QOpenGLWidget dengan desktop OpenGL 3.3 Core dan GLSL 330 |
| Akses fungsi grafis | QOpenGLFunctions_3_3_Core dan pemanggilan API OpenGL langsung |
| Import model | Assimp, baseline model pesawat GLB tanpa kompresi khusus |
| Matematika 3D | QVector3D, QMatrix4x4, QQuaternion |
| Pengendali timer | SessionController berbasis QObject, memakai clock monotonic |
| Persistensi | QJsonDocument dan QSaveFile, schema version dan backup valid |
| Komunikasi internal | Pemanggilan method dan Qt signals/slots |
| Resource | Qt Resource System untuk katalog, shader, model, tekstur, ikon, dan font lokal |
| Build | CMake dengan versi dependency dipin dan toolchain Windows yang konsisten |
| Packaging | windeployqt, penyertaan dependency Assimp, lalu portable launcher satu file |
| Output distribusi | FlightTimer.exe untuk Windows x64 |

UI menerima state dari satu SessionController. FlightSceneWidget membaca snapshot yang sama untuk menggambar scene. SessionController menjadi satu-satunya pemilik state sesi dan keputusan start, pause, resume, complete, serta cancel. Rendering tidak menulis progres atau menentukan hasil sesi.

Pisahkan modul sesuai tanggung jawab yang diperlukan, tanpa backend HTTP atau proses database. Struktur awal mencakup MainWindow, SessionController, LocalStore, RouteCatalog, FlightSceneWidget, dan ModelLoader. Gunakan Qt signals/slots untuk perubahan state dan hasil penulisan data.

Gunakan QLockFile untuk menjamin satu proses penulis per profil. QLocalServer/QLocalSocket boleh digunakan sebagai IPC lokal untuk meminta jendela yang sedang berjalan menjadi aktif ketika executable dibuka lagi. Ini hanya komunikasi pada komputer yang sama dan tidak memerlukan internet. Proses kedua tidak boleh menulis data profil.

Gunakan rilis stabil Qt 6 dan Assimp yang kompatibel dengan toolchain yang dipilih. Catat versi persis, cara memperoleh dependency, dan konfigurasi build yang telah diuji. Jangan mencampur library MSVC dan MinGW dalam satu build. Untuk baseline, gunakan satu kit Qt MSVC x64 beserta dependency yang dibangun untuk kit tersebut.

## 4. Definisi paket mandiri dan offline

- File distribusi mengemas aplikasi native, Qt runtime yang dibutuhkan, Assimp, plugin Windows, aset, dan resource lokal.
- Pengguna menjalankan aplikasi tanpa memasang Qt, compiler, CMake, database, atau web server.
- Aplikasi berkomunikasi antarbagian melalui method dan signals/slots. Tidak ada panggilan API eksternal pada seluruh fitur versi tugas.
- Katalog rute berupa data statis terkurasi yang dibundel saat build.
- Model pesawat, tekstur Bumi, shader GLSL, font, ikon, dan audio yang digunakan harus tersedia lokal sejak peluncuran pertama.
- Model GLB baseline memuat mesh dan tekstur yang diperlukan tanpa URL luar, Draco, KTX2, atau decoder tambahan yang tidak dibundel.
- Aset dapat diakses melalui Qt Resource System. ModelLoader membaca GLB dari byte resource menggunakan Assimp, termasuk tekstur embedded jika dipakai.
- Internet boleh digunakan developer untuk mengambil dependency, menyiapkan aset, dan memverifikasi katalog. Hasil akhir diuji dengan jaringan dimatikan sejak sebelum peluncuran pertama.
- Seluruh layar dan fitur versi tugas harus berjalan offline, termasuk Credits, riwayat, pengaturan, pemulihan data, dan mode demo. Tidak ada aktivasi, login online, telemetry, font CDN, atau download aset saat runtime.
- Pembaruan aplikasi dan katalog dilakukan melalui distribusi executable versi baru. Auto-update online masuk pengembangan berikutnya.
- Satu file distribusi tidak berarti aplikasi memodifikasi isi executable untuk menyimpan progres. Launcher boleh mengekstrak runtime ke direktori sementara, sedangkan progres disimpan pada folder data aplikasi Windows yang stabil.
- Windows dan driver GPU yang mendukung desktop OpenGL 3.3 tetap merupakan prasyarat perangkat. Paket tidak perlu menyertakan driver GPU.

## 5. Fitur wajib dan prioritas

### Wajib selesai untuk versi tugas

1. Beranda yang langsung dapat dipakai dengan satu profil lokal.
2. Globe Bumi bertekstur, model pesawat 3D impor, dan jalur penerbangan yang dirender langsung melalui OpenGL.
3. Pemilihan asal/tujuan dari katalog rute beserta durasi referensi.
4. Label aktivitas opsional dan boarding pass sederhana.
5. Countdown, progres rute, pause, resume, dan pembatalan melalui konfirmasi.
6. Auto-pause saat aplikasi ditutup serta pemulihan saat dibuka kembali.
7. Penyimpanan lokal yang bertahan setelah restart aplikasi/komputer.
8. Ringkasan pendaratan, riwayat, dan statistik dasar.
9. Rotate, zoom, reset kamera, serta pengaturan pencahayaan siang/malam.
10. Mode demo 60 detik dengan penanda dan pengecualian dari statistik normal.
11. Build Windows portable yang sudah diuji dalam keadaan offline.
12. Tampilan Credits yang dapat diakses pengguna, berisi nama dan NIM seluruh pembuat aplikasi.

### Setelah alur inti berfungsi

Audio ambience lokal, suara selesai, ekspor/impor backup melalui dialog file, dan polishing animasi dapat dikerjakan jika waktu tersedia. Multi-user, sinkronisasi cloud, login, pembayaran, pemblokiran aplikasi, multiplayer, leaderboard, pencarian penerbangan live, dan cuaca real-time masuk pengembangan berikutnya.

## 6. Alur penggunaan dan layar

1. Pengguna menjalankan FlightTimer.exe.
2. Aplikasi memuat profil dan riwayat lokal. Pada penggunaan pertama, aplikasi membuat data awal otomatis.
3. Beranda menampilkan globe Bumi dan tombol Mulai Perjalanan. Jika ada sesi paused, tampilkan Lanjutkan Perjalanan.
4. Pengguna memilih asal, lalu tujuan dari rute yang tersedia, kemudian membaca durasi penerbangan referensi.
5. Pengguna dapat mengisi aktivitas, misalnya Mengerjakan laporan CG.
6. Boarding pass memperlihatkan asal, tujuan, aktivitas, dan durasi.
7. Saat Mulai Penerbangan ditekan, SessionController membuat dan menyimpan sesi, kemudian memulai waktu aktif.
8. UI menampilkan countdown dan pesawat mengikuti rute berdasarkan progres SessionController.
9. Pengguna dapat menjeda, melanjutkan, atau membatalkan sesi.
10. Ketika durasi aktif terpenuhi, SessionController menyimpan completed dan UI menampilkan pendaratan.
11. Pengguna membuka riwayat atau membuat perjalanan baru.
12. Pengguna dapat membuka Credits dari beranda atau menu aplikasi, termasuk sebelum memulai sesi.

| Layar/panel | Komponen |
| --- | --- |
| Beranda | Globe, Mulai Perjalanan, Lanjutkan jika ada, akses riwayat, pengaturan, dan Credits |
| Pilihan rute | Asal, tujuan, durasi referensi, aktivitas opsional, preview lintasan |
| Boarding pass | Ringkasan dan tombol mulai/kembali |
| In-flight | Rute, pesawat, HH:MM:SS, persentase, perkiraan selesai, Jeda/Lanjutkan, Akhiri Sesi |
| Pendaratan | Durasi fokus, jarak rute, progres 100%, penerbangan baru dan beranda |
| Riwayat | Sesi selesai/dibatalkan, detail, dan statistik |
| Pengaturan | Rotasi globe, mode pencahayaan, reset kamera, lokasi data lokal |
| Credits | Nama dan NIM seluruh pembuat, tombol kembali, informasi aplikasi opsional |

Gunakan layout desktop yang memanfaatkan ruang horizontal dan tetap nyaman saat jendela diperkecil. Target minimum layout 1024 × 640. Desain mobile pada Stitch diadaptasi ke jendela desktop dengan hierarki dan tema yang sama.

## 7. Rute, durasi, dan data penerbangan

Durasi fokus mengikuti referensi penerbangan nyata dengan rasio waktu 1 banding 1. Pengguna memilih rute setelah melihat durasi tersebut. Sesi panjang dapat diselesaikan dalam beberapa periode melalui pause dan resume.

Setiap rute memiliki origin, destination, duration_seconds, duration_basis, source_url, verified_at, dan enabled. Durasi referensi disimpan bersama sumber terbitan maskapai. Kondisi operasional dan jadwal dapat menyebabkan durasi aktual berbeda. UI memakai label Durasi penerbangan referensi.

### Katalog minimum

Pilihan berikut memakai referensi yang sudah ditelusuri dalam PRD sebelumnya. Agent memverifikasi kecocokan airport/kota saat menyiapkan seed. Nilai representatif dari sumber berupa rentang dicatat secara eksplisit sebagai pilihan katalog.

| Asal | Tujuan | Durasi referensi | Dasar |
| --- | --- | --- | --- |
| Jakarta CGK | Surabaya SUB | 95 menit | Garuda, sekitar 1 jam 35 menit |
| Denpasar DPS | Surabaya SUB | 75 menit | Garuda, sekitar 1 jam 15 menit |
| Jakarta CGK | Singapura SIN | 105 menit | Singapore Airlines, rentang sekitar 1 jam 45 menit–2 jam 5 menit |
| Singapura SIN | Osaka KIX | 380 menit | Singapore Airlines, rentang sekitar 6 jam 20–30 menit |
| Singapura SIN | Nagoya NGO | 400 menit | Singapore Airlines, sekitar 6 jam 40 menit |
| Singapura SIN | Fukuoka FUK | 360 menit | Singapore Airlines, sekitar 6 jam |

- Data airport memuat ID, nama kota, negara, kode IATA, latitude, longitude, dan timezone.
- Tujuan dibatasi pada rute yang tersedia dari asal. Rute balik merupakan record terpisah dengan durasi tersendiri.
- Pengguna melihat durasi sebelum mulai. Durasi mode normal berasal dari katalog.
- Simpan snapshot rute dan durasi dalam sesi agar pembaruan katalog menjaga riwayat konsisten.
- Countdown memakai HH:MM:SS untuk mendukung sesi panjang.
- Perkiraan selesai dihitung dari waktu sekarang ditambah sisa durasi aktif, lalu diperbarui ketika resume.
- Jarak rute memakai jarak great-circle antarairport dan berlabel Jarak rute.
- Catatan URL sumber tersedia sebagai metadata lokal. Penggunaan aplikasi tidak membuka sumber tersebut secara otomatis.

## 8. Implementasi OpenGL dan aset 3D

### 8.1 Pemenuhan requirement OpenGL

Scene utama harus memakai QOpenGLWidget dengan desktop OpenGL secara eksplisit. UI lain boleh memakai Qt Widgets biasa. Penggunaan OpenGL harus dapat ditelusuri dari inisialisasi context sampai draw call pada source code.

Sebelum membuat widget, minta context desktop OpenGL 3.3 Core melalui QSurfaceFormat. Saat context tersedia, periksa versi, profile, dan isOpenGLES. Catat vendor, renderer, versi OpenGL, dan GLSL untuk bukti demonstrasi. Context OpenGL ES atau context desktop di bawah target tidak memenuhi baseline ini. Jika tidak kompatibel, tampilkan kebutuhan perangkat dengan jelas dan jangan mengklaim renderer OpenGL berhasil dijalankan.

| Tahap | Implementasi |
| --- | --- |
| initializeGL | Inisialisasi fungsi OpenGL, depth testing, shader, VAO, VBO, EBO, dan tekstur |
| resizeGL | Perbarui aspect ratio, projection matrix, dan viewport sesuai ukuran framebuffer |
| paintGL | Bersihkan color/depth buffer, pasang uniform, lalu gambar Bumi, pesawat, marker, dan rute |
| Draw call | Gunakan glDrawElements atau glDrawArrays untuk geometri scene |
| Cleanup | Hapus resource GPU ketika context yang benar sedang current dan tangani pembuatan ulang context |

Shader GLSL menerapkan transformasi model, view, dan projection, texture sampling, serta pencahayaan sederhana. Gunakan resource GPU yang dibuat dengan context valid. Jangan membuat buffer, texture, atau shader dalam constructor sebelum context tersedia.

### 8.2 Objek dan aset

- Bumi berupa sphere bertekstur. Mesh sphere boleh dibuat secara prosedural atau diimpor.
- Pesawat wajib berupa model 3D impor pada paket final, dengan format baseline GLB. Model yang sudah dibuat boleh digunakan.
- Assimp membaca mesh, indeks, normal, UV, dan material yang relevan. Data tersebut diunggah ke buffer OpenGL dan digambar oleh renderer aplikasi.
- Minimal satu aset model 3D impor harus benar-benar dimuat dan dirender. Screenshot atau sprite pesawat tidak memenuhi requirement ini.
- Normalisasi skala dan orientasi model agar arah depan pesawat sesuai arah terbang. Gunakan shader sederhana dengan material dasar, tanpa keharusan membuat renderer PBR penuh.
- Batasi kompleksitas model dan resolusi tekstur sesuai perangkat demo. Cantumkan sumber, pembuat, lisensi, dan modifikasi aset dalam repository.
- Fallback geometris boleh membantu pengembangan. Build final tetap harus lulus pengujian dengan model impor yang ditetapkan.

### 8.3 Geometri rute dan animasi

Konversi latitude dan longitude airport menjadi titik pada sphere dengan satu konvensi sumbu yang terdokumentasi. Selaraskan orientasi mesh dan offset UV tekstur Bumi dengan posisi marker. Verifikasi Jakarta, Denpasar, Surabaya, dan Singapura secara visual.

Lintasan menggunakan interpolasi great-circle di antara dua arah unit sphere, kemudian dinaikkan sedikit dari permukaan. Pesawat bergerak berdasarkan progress waktu aktif, dengan posisi awal, tengah, dan akhir yang sesuai pada 0%, 50%, dan 100%. Orientasi pesawat mengikuti tangent lintasan dan arah atas lokal. Tangani rute degenerat tanpa pembagian nol.

Timer dan animasi memakai snapshot yang sama. Saat pause, progres rute dan posisi pesawat berhenti. Kamera masih dapat diputar. Rotasi globe, marker, rute, dan pesawat harus memakai parent transform yang konsisten agar objek tidak terlepas dari posisi geografisnya.

### 8.4 Kamera, cahaya, dan kinerja

- Sediakan orbit/rotate, zoom dengan batas wajar, dan reset kamera.
- Mode siang/malam mengubah pengaturan cahaya visual. Fitur ini tidak memerlukan data astronomi atau cuaca live.
- Simpan auto_rotate dan lighting_mode sebagai preferensi lokal.
- Target awal minimal 30 FPS pada laptop Windows demonstrasi dengan ukuran jendela 1280 × 720. Catat perangkat dan kondisi pengukurannya.
- QTimer dapat meminta repaint saat scene terlihat. Saat minimized, repaint boleh dihentikan untuk menghemat resource, sementara timer fokus tetap berjalan.
- Pemuatan atau pemrosesan aset tidak boleh memblokir event loop dalam waktu lama. Jika memakai worker, operasi GPU tetap dilakukan pada context yang sesuai.
- Jika shader atau model gagal dimuat, tampilkan error yang bisa ditindaklanjuti dan pertahankan akses ke kontrol sesi. Error tersebut tetap merupakan kegagalan acceptance scene pada build final.
- Seluruh path resource harus independen dari current working directory.

### 8.5 Bukti untuk tugas Komputer Grafis

README dan demo harus menunjuk implementasi OpenGL, model impor, buffer geometri, shader, texture mapping, transformasi, pencahayaan, kamera perspektif, serta animasi pesawat. Sertakan tangkapan scene dan informasi context dari build Windows yang diuji. Pemakaian model siap pakai tetap diikuti implementasi rendering dan transformasi di dalam aplikasi.

## 9. Timer dan state machine

| State | Makna | Transisi |
| --- | --- | --- |
| Draft | Pengaturan dan preview sebelum sesi dibuat | Running setelah start tersimpan |
| Running | Waktu fokus sedang dihitung SessionController | Paused, Completed, Cancelled |
| Paused | Akumulasi waktu dibekukan | Running atau Cancelled |
| Completed | Target durasi tercapai dan hasil tersimpan | Final |
| Cancelled | Pengguna menghentikan lebih awal | Final |

SessionController memakai QElapsedTimer atau abstraksi clock monotonic yang setara untuk menghitung waktu aktif. QTimer hanya memicu evaluasi dan pembaruan UI, bukan menghitung waktu dengan menjumlahkan jumlah tick. Pengubahan jam Windows tidak mengubah progres. Timestamp kalender digunakan untuk tanggal riwayat dan perkiraan selesai.

Waktu aktif merupakan akumulasi segmen running, dibatasi target_ms. Progress adalah waktu aktif dibagi target. Waktu pause tidak dihitung. Posisi pesawat diturunkan dari progress yang sama. Jika event loop terlambat memproses pembaruan, controller menghitung ulang selisih waktu monotonic yang sebenarnya.

Start dan resume harus memiliki hasil persistensi yang jelas sebelum segmen running baru dimulai. Pause membekukan waktu terlebih dahulu, kemudian menyimpan hasil. Saat target tercapai, bekukan nilai pada target dan simpan completed tepat satu kali. UI membedakan sedang menyimpan, tersimpan, dan gagal simpan. Retry menggunakan identitas sesi yang sama dan tidak menambahkan waktu atau hasil ganda.

### Pause otomatis dan lifecycle

| Peristiwa | Perilaku |
| --- | --- |
| Klik Jeda | Bekukan waktu aktif dan simpan paused |
| Klik Lanjutkan | Simpan transisi lalu mulai segmen monotonic baru |
| Diminimalkan atau berpindah ke program lain | Sesi tetap berjalan, rendering boleh berhenti sementara |
| Tutup jendela atau pilih Keluar | Pause, simpan, kemudian tutup aplikasi |
| Windows suspend/hibernate | Bekukan sesi dan simpan checkpoint ketika notifikasi tersedia |
| Windows resume | Tetap paused dan tunggu Lanjutkan |
| Scene OpenGL gagal atau dibuat ulang | Controller dan data sesi tetap tersedia, UI menampilkan error scene |
| Proses crash, force kill, atau listrik mati | Pada startup pulihkan checkpoint sebagai paused |

Tangani penutupan normal melalui closeEvent dan jalur Keluar yang sama. Tahan penutupan sampai penyimpanan selesai, cegah pemanggilan berulang, lalu keluar. Jika gagal menyimpan, tampilkan coba lagi atau kembali ke aplikasi. Jangan mengandalkan destructor atau aboutToQuit sebagai satu-satunya kesempatan menyimpan.

Integrasikan notifikasi daya Windows melalui native event filter dan WM_POWERBROADCAST untuk suspend/resume. Monotonic clock sendiri tidak cukup untuk mengecualikan sleep. Pada resume, tangani pemulihan sebelum evaluasi completion agar selisih selama sleep tidak menghasilkan completed. Jika notifikasi sebelum suspend tidak sempat ditangani, gunakan checkpoint terakhir sebagai batas pemulihan yang konservatif. Verifikasi perilaku pada perangkat Windows target dan dokumentasikan keterbatasan notifikasi OS.

Simpan checkpoint running setiap 5 detik serta pada start, pause, resume, cancel, complete, dan close. Setiap record running pada startup dipulihkan menjadi paused pada akumulasi checkpoint terakhir. Jangan menambahkan waktu selama aplikasi tertutup atau menyelesaikan sesi karena waktu kalender telah lewat.

Crash dapat kehilangan sekitar satu interval checkpoint, dengan tambahan ketidakpastian akibat I/O atau kegagalan sistem. Dokumentasikan batas ini. Hindari pekerjaan berat yang memblokir event loop dan menunda checkpoint.

Hanya satu sesi running/paused yang dapat dimiliki profil. Start baru mengarahkan pengguna ke sesi tersebut. Klik ganda dan retry tidak boleh menggandakan sesi, akumulasi waktu, atau statistik.

## 10. Penyimpanan lokal

Gunakan direktori stabil dari QStandardPaths::AppDataLocation, dengan organizationName dan applicationName yang ditetapkan sejak versi awal. Letakkan data pada subfolder app-data. Tampilkan lokasi absolut aktual pada Pengaturan dan dokumentasikan pada README. Lokasi data tidak mengikuti direktori ekstraksi launcher atau current working directory.

| Berkas | Isi |
| --- | --- |
| state.json | schema_version, revision, active_session_id, daftar sesi, preferensi |
| state.backup.json | Snapshot valid sebelumnya untuk pemulihan |
| File temporary penulisan | Kandidat snapshot baru sebelum commit |

Data satu sesi memuat ID, snapshot rute, aktivitas, target_ms, accumulated_active_ms, state, started_at, ended_at, pause_reason, dan is_demo. Gunakan ID unik dan integer 64-bit untuk perhitungan durasi. Preferensi memuat auto_rotate dan lighting_mode. Validasi nilai, state, hubungan sesi aktif, serta batas durasi sebelum memakai data.

LocalStore menjadi satu-satunya akses penyimpanan. Serialisasikan penulisan agar checkpoint dan aksi pengguna tidak saling menimpa. Jika menggunakan worker I/O, kirim snapshot immutable dengan nomor revision dan tunggu hasil yang sesuai. Jangan menulis revision lama setelah revision baru.

Gunakan QJsonDocument untuk serialisasi dan QSaveFile untuk commit kandidat di direktori yang sama. Nonaktifkan direct-write fallback agar kegagalan membuat file sementara tidak menimpa file utama secara langsung. Periksa hasil write dan commit. Pertahankan backup snapshot valid sebelumnya dengan prosedur yang tidak menghancurkan salinan valid terakhir jika commit gagal. Atomic commit membantu menghindari file setengah tertulis, tetapi tidak menjamin bebas kehilangan data saat kerusakan perangkat atau listrik mati.

Saat startup, validasi schema dan struktur. Jika file utama rusak, pulihkan backup yang valid dengan notifikasi. Jika keduanya rusak, pertahankan file untuk diagnosis dan minta keputusan pengguna sebelum reset. Schema lebih baru daripada versi aplikasi menghasilkan pesan kompatibilitas yang jelas.

Update aplikasi mempertahankan identity dan lokasi data. Migrasi schema membuat backup lebih dahulu. Aplikasi dapat dijalankan dari lokasi executable read-only selama folder data Windows dan direktori ekstraksi launcher dapat ditulis.

Ekspor/impor backup opsional menggunakan QFileDialog. Jika diimplementasikan, validasi schema dan pause sesi sebelum impor, lalu buat backup otomatis. Membawa executable saja ke komputer lain tidak membawa riwayat. Pemindahan progres memerlukan penyalinan data lokal atau fitur backup.

## 11. Kontrak internal

Kontrak berikut berupa method C++ dan signals/slots. Tidak diperlukan REST API atau layanan jaringan.

| Operasi | Tanggung jawab |
| --- | --- |
| getAppState | Membaca profil lokal, sesi aktif, dan preferensi |
| listRoutes | Mengambil katalog lokal melalui RouteCatalog |
| startSession | Membuat sesi dari route ID dan aktivitas |
| pauseSession / resumeSession | Mengubah state sesi aktif |
| cancelSession | Menyimpan pembatalan setelah konfirmasi UI |
| listHistory / getStats | Membaca riwayat dan agregasi |
| updatePreferences | Menyimpan pilihan visual |
| revealDataFolder | Membuka lokasi data lokal melalui sistem operasi |
| sessionStateChanged | Signal snapshot timer dan state terbaru |
| persistenceResult / appError | Signal status penyimpanan dan error yang bisa ditampilkan |

UI dan renderer tidak memodifikasi record sesi atau file secara langsung. Controller memvalidasi route ID, status sesi, dan payload. Tombol yang sedang diproses dinonaktifkan sementara, tetapi controller tetap harus menolak aksi ganda atau transisi yang tidak sah.

FlightSceneWidget menerima snapshot read-only berisi rute, progress, status, dan preferensi visual. Preview rute sebelum start tidak membuat sesi. Kegagalan scene tidak mengubah riwayat dan tidak membuat sesi selesai. Operasi OpenGL hanya dilakukan saat context yang sesuai sedang current.

## 12. Riwayat dan statistik

Riwayat diurutkan dari terbaru. Setiap entri menampilkan aktivitas, asal/tujuan, tanggal mulai, durasi target, waktu aktif aktual, dan status. Sesi paused ditampilkan pada akses Lanjutkan Perjalanan.

| Metrik | Definisi |
| --- | --- |
| Total waktu fokus | Akumulasi waktu aktif completed dan cancelled normal |
| Penerbangan selesai | Jumlah completed normal |
| Kota dikunjungi | Tujuan unik dari completed normal |
| Jarak terkumpul | Total jarak rute completed normal |

Waktu parsial sesi cancelled masuk total waktu fokus. Kunjungan dan jarak penuh bertambah setelah completed. Statistik diturunkan dari record sesi sehingga reload menjaga hasil konsisten. Sesi demo dikecualikan dari agregasi normal.

## 13. Mode demo dan desain

Mode demo menyediakan sesi 60 detik yang dipilih secara eksplisit dan berlabel Mode Demo sepanjang perjalanan. Durasi penerbangan referensi tetap terlihat sebagai konteks rute. is_demo disimpan dalam record dan sesi demo dapat ditampilkan melalui filter tersendiri.

Desain mengikuti tema navy gelap, aksen cyan, globe dominan, dan hierarki UI dari referensi Stitch. Kontrol utama menggunakan label yang langsung dipahami, termasuk Mulai, Jeda, Lanjutkan, dan Akhiri Sesi. Semua status memakai teks selain warna. Beri label form, visible keyboard focus, kontras yang baik, dan ukuran kontrol yang nyaman.

Gunakan empty state pada riwayat baru, indikator loading aset lokal, error penyimpanan, dan pemberitahuan pemulihan checkpoint. Pengguna dapat mengerjakan tugas pada program lain sementara timer berjalan.

### Credits wajib

Sediakan tombol atau menu Credits yang terlihat dari beranda atau navigasi utama. Pengguna dapat membukanya tanpa memulai maupun menyelesaikan sesi. Jika dibuka selama penerbangan, timer tetap mengikuti state sesi yang sedang berjalan. Kembali dari Credits tidak membuat sesi baru atau menghapus progres.

Tampilan wajib memuat nama lengkap dan NIM setiap anggota pembuat aplikasi. Peran anggota, nama tim, mata kuliah, dan versi aplikasi boleh ditambahkan. Pengakuan sumber aset atau penggunaan AI boleh tampil sebagai informasi tambahan, tetapi daftar pembuat tetap harus jelas dan lengkap.

Data Credits dibundel sebagai resource lokal. Isi awal berikut hanya placeholder pengembangan dan harus diganti dengan daftar anggota sebenarnya sebelum pengumpulan.

| Nama lengkap | NIM |
| --- | --- |
| [NAMA ANGGOTA 1] | [NIM ANGGOTA 1] |
| [NAMA ANGGOTA 2, JIKA ADA] | [NIM ANGGOTA 2, JIKA ADA] |

Tambahkan baris sesuai jumlah anggota. Teks harus terbaca, tidak terpotong, dan panel dapat di-scroll bila diperlukan. Tombol kembali dapat digunakan dengan mouse maupun keyboard. Credits harus tetap berfungsi saat internet dimatikan.

## 14. Packaging Windows

### 14.1 Target distribusi

Output untuk pengguna adalah satu file distribusi FlightTimer.exe yang membuka aplikasi tanpa instalasi dependency developer. Baseline packaging memakai portable launcher yang mengekstrak paket native ke direktori sementara, menjalankan FlightTimerApp.exe, menunggu aplikasi selesai, kemudian membersihkan resource sementara sesuai kemampuan launcher.

windeployqt menghasilkan folder deployment, bukan otomatis satu executable mandiri. Tahap build harus menambahkan portable launcher yang sudah diuji untuk membungkus folder tersebut. Pilih dan pin tool launcher pada implementasi, sertakan konfigurasi serta lisensinya. Jangan menyerahkan executable native yang masih bergantung pada DLL di komputer developer sebagai hasil final.

### 14.2 Isi dan proses paket

- Bangun Release x64 dengan toolchain Qt dan Assimp yang konsisten.
- Jalankan windeployqt pada executable native hasil build.
- Sertakan dependency non-Qt, khususnya Assimp dan runtime compiler yang diperlukan, lalu verifikasi secara terpisah.
- Sertakan plugin platform Windows, model, tekstur, shader, font, katalog, serta pemberitahuan lisensi yang relevan.
- Aset Qt Resource System dapat ditanam pada executable native. DLL runtime tetap ikut di dalam paket distribusi.
- Konfigurasi plugin dan path harus bekerja dari direktori ekstraksi yang berubah antar-peluncuran.
- Launcher tidak boleh membutuhkan admin, installer online, atau pengunduhan saat runtime.
- Launcher harus meneruskan peluncuran kedua dengan benar, sementara lock profil tetap dipegang proses aplikasi native yang aktif.
- Data progres disimpan di AppDataLocation yang stabil dan tidak ikut terhapus ketika direktori sementara dibersihkan.
- Pertahankan dynamic linking Qt pada baseline. Build Qt statis menjadi opsi terpisah dengan peninjauan lisensi dan konfigurasi sendiri.

### 14.3 Verifikasi hasil

Uji pada Windows 10/11 x64 yang kompatibel dengan versi Qt pilihan, tanpa Qt SDK, compiler, atau dependency developer. Catat versi OS, GPU, driver, context OpenGL aktual, dan toolchain. Mesin harus memiliki driver yang mendukung desktop OpenGL 3.3.

Jalankan first launch offline dari lokasi berbeda, termasuk path dengan spasi dan karakter non-ASCII. Verifikasi pemuatan plugin, shader, model, tekstur, timer, simpan, close/reopen, dan peluncuran kedua. Berikan SHA-256 dari file distribusi final. Jika belum ada code signing, catat status unsigned dan hasil pembukaan yang benar-benar diuji.

Folder deployment native dapat menjadi artifact diagnosis tambahan. Target satu file distribusi dianggap belum selesai sampai portable launcher benar-benar berhasil dibuat dan diuji.

## 15. Acceptance criteria

| ID | Skenario | Hasil lulus |
| --- | --- | --- |
| AC-01 | First launch offline | FlightTimer.exe membuka beranda dan membuat data lokal otomatis |
| AC-02 | Paket mandiri | Mesin Windows uji menjalankan paket tanpa Qt SDK, compiler, database, atau API luar |
| AC-03 | Aset lokal | Bumi, pesawat, shader, font, ikon, serta katalog tampil tanpa jaringan |
| AC-04 | OpenGL langsung | Context desktop OpenGL minimal 3.3 Core terverifikasi dan draw call OpenGL tersedia pada source renderer |
| AC-05 | Model impor | Minimal model pesawat GLB impor benar-benar tampil sebagai mesh 3D melalui OpenGL |
| AC-06 | Konsep grafis | Texture mapping, transformasi, pencahayaan, kamera perspektif, dan animasi dapat ditunjukkan pada demo dan kode |
| AC-07 | Pilih rute | Asal/tujuan dan durasi sesuai katalog, durasi normal tidak dapat diganti |
| AC-08 | Durasi panjang | Timer mendukung rute lebih dari 6 jam dengan HH:MM:SS dan aritmetika yang benar |
| AC-09 | Start berulang | Klik ganda atau retry membuat satu sesi aktif |
| AC-10 | Progres scene | Pesawat sesuai titik awal, tengah, dan tujuan pada progress 0%, 50%, dan 100% |
| AC-11 | Kamera dan cahaya | Rotate, zoom, reset, serta siang/malam bekerja tanpa mengubah waktu aktif |
| AC-12 | Pause/resume | Waktu paused tidak dihitung dan posisi pesawat ikut berhenti |
| AC-13 | Minimize dan pindah program | Sesi terus berjalan dan UI kembali ke progres yang benar |
| AC-14 | Close/reopen | Menutup saat running menyimpan paused, pembukaan berikutnya menunggu Lanjutkan |
| AC-15 | Force kill/restart | Sesi dipulihkan paused dari checkpoint tanpa menghitung waktu aplikasi tertutup |
| AC-16 | Sleep/resume | Sleep tidak membuat progres melonjak atau sesi selesai, resume tetap paused |
| AC-17 | Perubahan jam Windows | Perubahan jam kalender tidak mengubah akumulasi waktu fokus |
| AC-18 | Complete/cancel | Hasil tersimpan sekali dan statistik sesuai definisi |
| AC-19 | Gagal simpan | UI menampilkan error, salinan valid bertahan, retry menjaga konsistensi |
| AC-20 | Backup recovery | File rusak ditangani melalui backup atau keputusan pemulihan tanpa reset diam-diam |
| AC-21 | Single instance | Exe kedua mengaktifkan jendela lama tanpa dua proses menulis profil |
| AC-22 | Mode demo | Sesi 60 detik bekerja dan tidak menambah statistik normal |
| AC-23 | Paket final | Satu file distribusi berhasil mengekstrak, menjalankan, dan memuat seluruh dependency pada Windows offline |
| AC-24 | Pembaruan executable | Versi baru dengan identity sama menemukan riwayat lokal lama |
| AC-25 | GPU tidak kompatibel | Aplikasi menampilkan error kebutuhan OpenGL yang jelas tanpa menyatakan scene berhasil |
| AC-26 | Kinerja scene | Minimal 30 FPS pada perangkat demo dan kondisi pengukuran yang dicatat |
| AC-27 | Akses Credits | Credits dapat dibuka dari beranda sebelum sesi, menampilkan nama dan NIM seluruh pembuat tanpa placeholder, dan memiliki tombol kembali |
| AC-28 | Standalone menyeluruh | Semua layar dan fitur versi tugas termasuk Credits bekerja sejak first launch tanpa internet atau unduhan tambahan |
| AC-29 | Credits selama sesi | Membuka dan menutup Credits mempertahankan state dan progres sesi sesuai aturan timer |

Gunakan Qt Test atau test runner C++ setara untuk state timer, clock terkontrol, pemulihan checkpoint, aksi berulang, dan kegagalan penyimpanan. Uji durasi panjang dengan clock simulasi. Periksa matematika rute dan transformasi pada titik yang dikenal.

Lengkapi dengan smoke test pada paket Windows aktual, khususnya context OpenGL, visual model, sleep/resume, dependency, first launch offline, dan close/reopen. Catat hasil nyata dan bagian yang belum teruji. Build yang hanya dapat dijalankan di mesin developer belum memenuhi AC-02 dan AC-23.

## 16. Urutan implementasi dan handoff

1. Buat skeleton C++17, Qt Widgets, dan CMake. Buktikan context desktop OpenGL 3.3 serta draw call bekerja pada mesin Windows target.
2. Siapkan LocalStore, profil lokal, single-instance lock, dan SessionController. Selesaikan pause/resume, checkpoint, serta close/reopen.
3. Impor model pesawat dengan Assimp, render Bumi bertekstur, shader, pencahayaan, dan kamera melalui OpenGL.
4. Hubungkan katalog, preview great-circle, transformasi pesawat, dan progress timer dari satu sumber state.
5. Lengkapi pilihan rute, boarding pass, pendaratan, riwayat, statistik, pengaturan, Credits dengan nama/NIM sebenarnya, dan mode demo.
6. Integrasikan notifikasi daya Windows, recovery, error handling, dan pengujian terarah.
7. Buat folder deployment lengkap dengan windeployqt dan dependency lain, lalu bungkus menjadi FlightTimer.exe dan uji offline pada Windows.

Prioritaskan satu vertical slice yang dapat dibangun sejak awal, mulai aplikasi, pilih rute demo, jalankan animasi OpenGL, pause, tutup, dan lanjutkan dari data lokal. Tambahkan polishing setelah alur ini lulus.

Handoff meliputi source code, CMake, versi dependency dan toolchain, konfigurasi packaging, model serta lisensi, shader, katalog serta sumber, data nama/NIM pembuat untuk Credits, instruksi build, lokasi data, format backup, hasil pengujian, dan FlightTimer.exe yang benar-benar sudah dihasilkan.

README menjelaskan cara menjalankan, kebutuhan GPU/driver, penggunaan model impor, bagian kode OpenGL, pause saat keluar/sleep, lokasi progres, cara memindahkan data, dan prosedur demo. Jelaskan penggunaan AI untuk agentic development sesuai ketentuan tugas, serta bagian implementasi yang diverifikasi tim.

Jika executable belum dapat dibangun, launcher belum selesai, atau hasil belum diuji pada Windows, laporkan bagian tersebut secara eksplisit. PRD ini mendefinisikan kebutuhan dan bukan bukti bahwa aplikasi sudah selesai.

## 17. Referensi

### Desain

- [Presentasi Flight Timer, screenshot Stitch pada slide 5–7](https://www.canva.com/design/DAHanxaJrQw/eo58wjk6HSPoB1TxrmTRXQ/edit).

### Durasi rute

- [Garuda Indonesia, penerbangan ke Surabaya](https://www.garuda-indonesia.com/flights/id-id/penerbangan-ke-surabaya).
- [Singapore Airlines, Jakarta ke Singapura](https://www.singaporeair.com/my/en/plan-travel/destinations/flights-from-jakarta-to-singapore/).
- [Singapore Airlines, Singapura ke Jepang](https://www.singaporeair.com/sg/en/plan-travel/destinations/flights-from-singapore-to-japan/).

### Implementasi desktop dan grafis

- [Qt QOpenGLWidget, lifecycle dan rendering OpenGL](https://doc.qt.io/qt-6/qopenglwidget.html).
- [Qt QOpenGLFunctions_3_3_Core](https://doc.qt.io/qt-6/qopenglfunctions-3-3-core.html).
- [Qt QSurfaceFormat, konfigurasi context](https://doc.qt.io/qt-6/qsurfaceformat.html).
- [Qt QElapsedTimer, pengukuran waktu monotonic](https://doc.qt.io/qt-6/qelapsedtimer.html).
- [Qt QSaveFile, penulisan dan commit](https://doc.qt.io/qt-6/qsavefile.html).
- [Qt QStandardPaths, direktori data aplikasi](https://doc.qt.io/qt-6/qstandardpaths.html).
- [Qt Resource System](https://doc.qt.io/qt-6/resources.html).
- [Qt deployment Windows, windeployqt](https://doc.qt.io/qt-6/windows-deployment.html).
- [Assimp, repository resmi dan dokumentasi import model](https://github.com/assimp/assimp).
- [Windows WM_POWERBROADCAST](https://learn.microsoft.com/en-us/windows/win32/power/wm-powerbroadcast).

Referensi teknis mendasari pilihan implementasi. Versi library dan tool packaging yang dipakai harus dicatat pada implementasi. URL sumber durasi menjadi metadata pengembangan. Program final menjalankan fitur utama dari resource lokal yang dibundel.

