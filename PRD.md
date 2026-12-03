# PRD Flight Timer

Versi 5.1 — 3 Desember 2026

Status: spesifikasi produk dan implementasi

Deliverable: aplikasi desktop Windows portable dalam satu file distribusi FlightTimer.exe

## 1. Tujuan dan batas dokumen

Flight Timer adalah aplikasi desktop Windows untuk satu pengguna lokal. Aplikasi membingkai sesi fokus sebagai penerbangan virtual: pengguna memilih rute nyata dan durasi penerbangan, memulai sesi, lalu mengikuti perjalanan pesawat pada globe 3D. Timer, sesi, dan riwayat tetap konsisten setelah pause, penutupan aplikasi, pemulihan, dan restart komputer.

PRD ini menetapkan kebutuhan v5.1 untuk aplikasi lengkap tugas kampus dan menjadi pegangan UI/UX serta implementasi native. PRD menetapkan perilaku serta hierarki visual, bukan hasil build atau bukti kelulusan acceptance.

Implementasi tetap aplikasi offline C++17/Qt dengan scene OpenGL langsung, model pesawat GLB impor, profil lokal, dan paket Windows portable satu file. Pada booking baru, mode durasi default adalah Asli; pengguna juga dapat memilih mode Custom dengan target 1–1440 menit. UI memakai satu field Durasi penerbangan untuk nilai target terpilih. Mode Demo secara eksplisit memakai target 60 detik dan tetap terpisah dari statistik normal.

## 2. Keputusan produk dan lingkup

### 2.1 Keputusan yang dikunci

| Area | Keputusan |
| --- | --- |
| Platform dan bentuk | Aplikasi native Windows x64; deliverable satu file distribusi FlightTimer.exe |
| Pengguna dan data | Satu profil lokal, tanpa akun; data disimpan di komputer pengguna |
| Teknologi | C++17, Qt 6 Widgets, desktop OpenGL langsung |
| Scene | Globe Bumi, lintasan, dan pesawat 3D; minimal satu model pesawat impor format GLB |
| Durasi sesi | Booking baru default ke mode Asli; mode Custom 1–1440 menit tersedia dan dihitung sebagai sesi normal; UI menampilkan satu field Durasi penerbangan |
| Timer | Waktu aktif berbasis clock monotonic; pause tidak dihitung |
| Penutupan dan pemulihan | Penutupan normal auto-pause; checkpoint crash dipulihkan sebagai paused |
| Mode demo | Sesi eksplisit berdurasi 60 detik, diberi label, dikecualikan dari statistik normal |
| Desain visual | Redesign desktop menyeluruh dengan referensi kuat pada tampilan gelap FocusFlight yang dipilih pengguna |
| Bahasa antarmuka | Bahasa Indonesia yang fungsional, tanpa teks motivasi atau filler |
| Credits | Panel yang dapat dijangkau pengguna dan menampilkan empat nama serta NIM final di bagian 4.8 |
| Koneksi | Fitur aplikasi berjalan offline sejak first launch; tidak ada API eksternal saat runtime |

### 2.2 Termasuk dalam versi ini

- Booking rute, pilihan mode Asli atau Custom untuk Durasi penerbangan, dan aktivitas opsional.
- Boarding pass/ringkasan sebelum sesi dimulai.
- Penerbangan 3D dengan countdown, pause, resume, dan akhir sesi.
- Orbit/rotate, zoom, reset kamera, dan pilihan pencahayaan siang/malam.
- Layar kedatangan setelah sesi normal selesai serta pembuatan sesi berikutnya.
- Riwayat, statistik dasar, dan pemisahan sesi demo.
- Pengaturan lokal, Credits, persistensi, pemulihan data, dan penanganan error.
- Distribusi portable Windows offline beserta bukti pengujian aktual.

### 2.3 Tidak termasuk dalam versi ini

Tidak ada pemblokiran aplikasi, audio/ambience, keanggotaan atau membership, sinkronisasi, login, multiplayer, leaderboard, kursi/seat selection, rute acak, pencarian penerbangan live, cuaca real-time, pembayaran, telemetry, built-in export/import backup, atau auto-update online. Pengguna tetap dapat bekerja di aplikasi lain ketika timer berjalan. Fitur yang tidak termasuk ini tidak boleh muncul sebagai kontrol aktif atau seolah-olah tersedia.

## 3. Perjalanan utama dan perilaku lintas layar

1. Pengguna membuka FlightTimer.exe. Aplikasi memuat atau membuat profil lokal tanpa jaringan.
2. Beranda memperlihatkan scene globe desktop sebagai kanvas utama. Navigasi utama menyediakan Beranda, Riwayat, Pengaturan, dan Credits. Tidak ada statistik inline di beranda.
3. Pengguna memilih asal dan tujuan melalui kontrol booking ringkas serta kartu tujuan, lalu memilih mode Asli atau Custom. Booking baru default ke mode Asli. UI menampilkan satu nilai target berlabel Durasi penerbangan; durasi katalog tetap menjadi metadata rute.
4. Pada boarding pass, pengguna boleh memasukkan label aktivitas. Kolom kosong berarti sesi tanpa label; teks panjang tetap terbaca dan tidak menutupi kontrol utama.
5. Aplikasi menampilkan boarding pass berkontras kuat yang merangkum asal, tujuan, aktivitas, dan satu target sesi berlabel Durasi penerbangan. Mode Asli/Custom dan durasi katalog tidak ditampilkan sebagai nilai atau label terpisah. Demo menampilkan target 60 detik dan indikator Mode Demo.
6. Saat pengguna memilih Mulai Penerbangan, controller menyimpan sesi dahulu. Countdown dan animasi dimulai setelah transisi tersimpan.
7. Selama penerbangan, scene tetap dominan. Countdown, rute, progres, dan kontrol sesi ditampilkan ringkas. Pengguna dapat menjeda, melanjutkan, atau mengakhiri sesi melalui konfirmasi.
8. Jika sesi dijeda atau aplikasi ditutup, waktu aktif dibekukan. Membuka aplikasi lagi menyediakan tindakan Lanjutkan, tanpa menghitung waktu aplikasi tertutup.
9. Ketika target normal tercapai, hasil disimpan satu kali dan layar Kedatangan menampilkan ringkasan serta tindakan Sesi Baru dan Beranda.
10. Riwayat dan statistik dibuka lewat navigasi khusus. Pengaturan dan Credits dibuka sebagai panel kontekstual. Membuka atau menutup panel tersebut tidak membuat sesi baru dan tidak mengubah timer.
11. Mode Demo dipilih secara eksplisit dan meng-override target sesi menjadi 60 detik; UI menampilkan nilai tersebut di bawah Durasi penerbangan serta indikator Mode Demo. Demo tidak memakai target custom dan hasilnya tidak masuk agregasi statistik normal. Sesi Custom adalah sesi normal dan masuk statistik normal.

## 4. Struktur layar dan spesifikasi UI/UX

### 4.1 Prinsip komposisi desktop

Redesign memakai bahasa visual gelap FocusFlight pada komposisi desktop penuh. Scene 3D menjadi ruang utama; navigasi ramping dan kontrol booking mengambang secara ringkas di atas scene. Kartu tujuan menampilkan pilihan rute tanpa membuat layout terasa seperti formulir besar. Hindari komposisi split tetap yang mengunci scene dan sidebar pada dua kolom permanen.

Kontrol aktif penerbangan harus tenang dan sekunder terhadap scene, tetapi tetap mudah ditemukan dan dibaca. Boarding pass menjadi permukaan yang jelas berbeda dan sangat kontras terhadap tema gelap. Panel Kedatangan, Riwayat, Pengaturan, dan Credits dibuka sesuai konteks, menjaga hubungan dengan scene tanpa menampilkan semua panel sekaligus.

Gunakan bahasa visual referensi sebagai inspirasi desain, bukan penyalinan aset, source code, atau implementasi. Tidak ada ketergantungan pada Apple Maps atau API peta eksternal. Rincian layout, warna, dan komponen final diserahkan kepada implementasi UI selama hierarki dan acceptance di PRD ini terpenuhi.

### 4.2 Beranda dan booking

- Kanvas scene Bumi 3D menjadi fokus visual desktop.
- Navigasi utama tipis dan menyediakan akses Beranda, Riwayat, Pengaturan, serta Credits.
- Kontrol booking kompak memuat asal, kartu tujuan, pilihan mode Asli (default) atau Custom, satu field berlabel Durasi penerbangan yang menampilkan target terpilih, dan aksi lanjut. Aktivitas opsional diisi pada langkah boarding pass.
- Kartu destinasi menampilkan kota/kode bandara serta informasi yang perlu untuk membedakan rute; nilai durasi target hanya tampil pada field Durasi penerbangan.
- Tujuan yang tersedia bergantung pada asal. Mode Asli memakai durasi katalog sebagai target; mode Custom mengganti target sesi tanpa mengubah metadata katalog. Durasi katalog tidak perlu ditampilkan terpisah.
- Mode Custom menerima bilangan bulat 1–1440 menit dan inputnya bernilai awal 25 menit. Pertahankan nilai yang diedit saat pengguna berganti mode atau kembali ke draft selama aplikasi berjalan; jangan reset ke 25 menit setiap kali mode Custom dipilih. Mode sesi baru tetap default Asli.
- Jika ada sesi paused, tampilkan Lanjutkan Penerbangan dengan state yang jelas. Jangan membuat sesi kedua aktif.
- Beranda tidak menampilkan statistik atau metrik inline.
- Satu nilai Durasi penerbangan ditampilkan dengan ukuran teks minimal 18 px pada ukuran jendela minimum dan standar.

### 4.3 Boarding pass

- Ringkas asal, tujuan, kode airport, aktivitas bila ada, serta target sesi.
- Gunakan kontras visual kuat yang mudah dibedakan dari panel gelap sekelilingnya.
- Tampilkan satu nilai target sesi di bawah label Durasi penerbangan. Jangan tampilkan label mode Asli/Custom atau nilai durasi katalog terpisah pada boarding pass.
- Untuk Demo, field yang sama menampilkan 60 detik dan indikator Mode Demo; target ini meng-override pilihan durasi normal.
- Sediakan Mulai Penerbangan dan Kembali; navigasi keyboard mencapai kedua aksi.
- Kartu tidak menyiratkan pemilihan kursi atau durasi custom tanpa batas.

### 4.4 Penerbangan aktif

- Scene, posisi pesawat, dan progres rute mengikuti snapshot SessionController.
- Countdown memakai format HH:MM:SS dengan caption generik WAKTU FOKUS TERSISA dan ukuran baca minimal 18 px. Jangan tampilkan label mode Asli/Custom atau durasi katalog pada penerbangan aktif.
- Tampilkan asal/tujuan, status, progres, serta perkiraan selesai bila tersedia.
- Kontrol Jeda/Lanjutkan dan Akhiri Sesi ringkas, tidak memenuhi scene, dan tidak mengaburkan status.
- Akhiri Sesi meminta konfirmasi. Perjalanan yang berjalan tetap berjalan saat jendela diminimalkan atau pengguna berpindah aplikasi.
- Mode Demo memiliki penanda Mode Demo yang jelas selama sesi.

### 4.5 Kedatangan

Setelah target tercapai, tampilkan layar/panel Kedatangan dengan asal, tujuan, aktivitas jika ada, satu target berlabel Durasi penerbangan, waktu aktif aktual, jarak rute, dan status selesai. Jangan tampilkan mode Asli/Custom atau metadata durasi katalog sebagai label/nilai terpisah. Sediakan Sesi Baru dan Beranda. Setelah penyimpanan berhasil, status selesai, waktu aktif aktual, dan aksi Sesi Baru yang aktif menyampaikan hasil akhir; jangan menampilkan pesan sukses simpan yang persisten. Jika gagal, waktu tetap berhenti pada target, status belum tersimpan ditampilkan, Coba simpan lagi tersedia, dan Sesi Baru dinonaktifkan sampai retry berhasil. Sesi batal memiliki status dan detail riwayat yang berbeda dari completed.

### 4.6 Riwayat dan statistik

Riwayat diakses dari navigasi, bukan ditampilkan sebagai statistik di beranda. Urutkan entri terbaru lebih dahulu. Setiap entri memuat aktivitas, asal/tujuan, tanggal mulai, satu pasangan waktu aktif/target, dan status. Jangan tampilkan nilai durasi katalog atau suffix mode Asli/Custom; sesi Demo tetap diberi indikator Mode Demo. Sesi paused dapat dikunjungi melalui Beranda untuk tindakan Lanjutkan yang jelas.

Statistik dasar hanya berada di Riwayat. Perhitungan statistik diturunkan dari record sesi dan mengecualikan sesi demo sesuai bagian 6 dan 11. Tangani riwayat kosong dengan empty state informatif berbahasa Indonesia. Teks aktivitas yang panjang tidak boleh mendorong informasi penting keluar layar; teks dapat membungkus atau dipotong dengan cara yang tetap dapat diperiksa secara aksesibel.

### 4.7 Pengaturan

Pengaturan adalah panel kontekstual yang mudah ditutup dan mencakup:

- Auto-rotate globe.
- Mode pencahayaan siang/malam.
- Reset kamera.
- Lokasi absolut data lokal dan tindakan membuka folder tersebut.

Preferensi tersimpan secara lokal. Perubahan kamera atau pencahayaan tidak memengaruhi waktu sesi.

### 4.8 Credits

Panel Credits dapat dibuka dari navigasi tanpa perlu memulai sesi. Nama dan NIM tampil lengkap, tidak memakai placeholder, tidak terpotong, dan dapat dibaca pada ukuran minimum. Panel dapat di-scroll bila tinggi jendela mengharuskannya. Tombol Kembali atau aksi tutup panel dapat digunakan dengan mouse maupun keyboard.

| Nama lengkap | NIM |
| --- | --- |
| Edesius Jaty Giovanni | 245150200111021 |
| Alia Atikah Sana | 245150207111053 |
| Bagas Aditha Pratama | 245150207111030 |
| Yoga Kurniawan | 245150200111012 |

### 4.9 Ukuran, keyboard, dan teks

- Layout minimum yang didukung: 1024 × 640.
- Ukuran verifikasi desktop standar: 1280 × 720.
- Pada kedua ukuran, periksa tidak ada kontrol utama yang bertumpuk, terpotong, atau tertutup panel.
- Semua aksi utama dapat dicapai dan diaktifkan dengan keyboard; urutan fokus mengikuti struktur layar, fokus terlihat, Escape/aksi kembali menutup panel yang sesuai tanpa merusak sesi.
- Semua field memiliki label. Status error, loading, pemulihan, dan state sesi disampaikan dengan teks, bukan warna saja.
- Label, error, konfirmasi, dan status menggunakan Bahasa Indonesia langsung. Hapus slogan, motivasi, kalimat dekoratif, deskripsi berulang, status sukses simpan permanen, dan placeholder yang menyerupai data. Tampilkan hanya label, nilai, kontrol, serta status/error yang diperlukan.
- Gunakan label aksi yang jelas seperti Pilih Rute, Mulai Penerbangan, Jeda, Lanjutkan, Akhiri Sesi, Sesi Baru, Riwayat, Pengaturan, dan Credits.
- Durasi rute dan countdown memakai ukuran teks minimal 18 px.
- Uji kolom aktivitas dalam keadaan kosong serta dengan teks panjang; keduanya harus menjaga akses ke tombol utama dan ringkasan rute.

## 5. Katalog rute dan aturan durasi

### 5.1 Aturan

Booking baru selalu default ke mode Asli. Dalam mode ini target sesi normal sama dengan durasi katalog rute dengan rasio waktu 1 banding 1. Pengguna dapat memilih mode Custom dengan target bilangan bulat 1–1440 menit; nilai awal input custom adalah 25 menit. Pertahankan nilai yang diedit ketika pengguna berganti mode atau kembali ke draft selama aplikasi berjalan; jangan reset setiap kali mode Custom dipilih. Nilai custom yang tertahan tidak mengubah default mode Asli pada sesi baru.

Durasi penerbangan asli adalah metadata rute yang tidak berubah dan dipakai sebagai target mode Asli. UI menampilkan satu target sesi dengan label Durasi penerbangan; nilai durasi katalog tidak perlu ditampilkan terpisah. Sesi Custom adalah sesi normal, masuk statistik normal, dan tidak menggunakan flag demo. Setelah sesi dimulai, mode, target, dan metadata durasi katalog sesi tidak dapat diedit; pause, resume, close/reopen, dan recovery mempertahankan nilai yang sama.

Setiap record rute memuat origin, destination, duration_seconds sebagai durasi penerbangan asli/referensi, duration_basis, source_url, verified_at, dan enabled. Simpan snapshot referensi rute dan target sesi secara terpisah dalam record sesi supaya perubahan katalog tidak mengubah riwayat. Tujuan dibatasi oleh asal; rute balik merupakan record tersendiri. Metadata URL sumber lokal tidak dibuka otomatis oleh aplikasi.

Data airport memuat ID, nama kota, negara, kode IATA, latitude, longitude, dan timezone. Jarak dihitung dari great-circle antairport dan dilabeli Jarak rute.

### 5.2 Katalog minimum

Nilai rentang yang dikutip sumber ditetapkan sebagai nilai representatif katalog. Verifikasi kecocokan airport/kota saat menyiapkan seed.

| Asal | Tujuan | Durasi katalog (metadata, menit) | Dasar |
| --- | --- | --- | --- |
| Jakarta CGK | Surabaya SUB | 95 menit | Garuda, sekitar 1 jam 35 menit |
| Denpasar DPS | Surabaya SUB | 75 menit | Garuda, sekitar 1 jam 15 menit |
| Jakarta CGK | Singapura SIN | 105 menit | Singapore Airlines, rentang sekitar 1 jam 45 menit–2 jam 5 menit |
| Singapura SIN | Osaka KIX | 380 menit | Singapore Airlines, rentang sekitar 6 jam 20–30 menit |
| Singapura SIN | Nagoya NGO | 400 menit | Singapore Airlines, sekitar 6 jam 40 menit |
| Singapura SIN | Fukuoka FUK | 360 menit | Singapore Airlines, sekitar 6 jam |

Countdown mendukung HH:MM:SS untuk semua durasi rute dan target custom hingga 1440 menit. Perkiraan selesai berasal dari waktu kalender saat ini ditambah sisa waktu aktif dan diperbarui saat resume. Jam kalender hanya untuk timestamp riwayat/perkiraan selesai, bukan sumber hitung durasi.

## 6. Mode Demo dan pemisahan data

Mode Demo adalah pilihan eksplisit berdurasi tepat 60 detik yang meng-override target Asli maupun Custom. UI menampilkan target 60 detik di bawah field Durasi penerbangan dan memberi indikator Mode Demo sepanjang alur. Demo tidak memakai atau menyimpan target custom; schema menyimpannya sebagai duration_mode=real_flight, is_demo=true, dan target_ms=60000, serta membedakannya dari sesi normal di riwayat. Durasi Custom memakai is_demo=false. Sesi demo tidak masuk total fokus, penerbangan selesai, kota dikunjungi, atau jarak terkumpul statistik normal.

## 7. State dan aturan timer

### 7.1 State sesi

| State | Arti | Transisi sah |
| --- | --- | --- |
| Draft | Pilihan rute/aktivitas dan preview sebelum sesi dibuat | Running setelah start tersimpan |
| Running | Segmen waktu aktif sedang dihitung controller | Paused, Completed, Cancelled |
| Paused | Akumulasi waktu dibekukan | Running atau Cancelled |
| Completed | Target tercapai; hasil final dapat masih menunggu retry bila penyimpanan gagal | Final; retry penyimpanan memakai ID yang sama |
| Cancelled | Pengguna mengakhiri sebelum target setelah konfirmasi | Final |

Hanya satu sesi running atau paused yang dapat dimiliki profil. Membuat sesi lain mengarahkan pengguna ke sesi tersebut. Klik ganda, retry, atau signal ganda tidak boleh menggandakan sesi, waktu, hasil, atau statistik.

### 7.2 Clock dan akumulasi

SessionController berbasis QObject merupakan satu-satunya pemilik state sesi dan keputusan start, pause, resume, complete, serta cancel. Pakai QElapsedTimer atau clock monotonic setara. QTimer hanya memicu evaluasi dan refresh UI; timer tidak menghitung dengan menjumlahkan tick. Perubahan jam Windows tidak mengubah progres.

Waktu aktif adalah akumulasi segmen running dan dibatasi target_ms. Waktu pause tidak dihitung. Progress adalah waktu aktif dibagi target sesi tersimpan; posisi pesawat berasal dari rasio active_ms/target_ms yang sama untuk mode real_flight, custom, dan demo. Jika event loop terlambat, hitung selisih monotonic sebenarnya. Countdown mendukung integer 64-bit dan HH:MM:SS.

Start dan resume baru memulai segmen setelah hasil penyimpanan transisi yang diperlukan berhasil. Pause membekukan waktu terlebih dahulu kemudian meminta penyimpanan. Saat target tercapai, bekukan nilai tepat pada target dan simpan completed tepat satu kali. UI boleh menampilkan status penyimpanan sementara; setelah sukses, status selesai, durasi aktual, dan aksi Sesi Baru yang aktif menyampaikan hasil tanpa pesan sukses simpan persisten. Retry memakai ID sesi yang sama dan tidak menggandakan waktu atau hasil. Jika penyimpanan gagal, pertahankan state transisi sebagai belum tersimpan dan jangan menjalankan state berikutnya yang mensyaratkan commit; untuk completion, waktu tetap beku tepat pada target. Tampilkan error dan jalur coba lagi/kembali yang menjaga state.

### 7.3 Lifecycle, tutup, crash, dan sleep

| Peristiwa | Perilaku wajib |
| --- | --- |
| Jeda | Bekukan akumulasi monotonic, simpan paused |
| Lanjutkan | Simpan transisi, mulai segmen monotonic baru |
| Minimize / pindah aplikasi | Sesi tetap running; rendering boleh berhenti |
| Tutup / Keluar normal | Auto-pause dan simpan sebelum jendela ditutup |
| Windows suspend/hibernate | Bekukan dan checkpoint bila notifikasi tersedia |
| Windows resume | Tetap paused; jangan menghitung waktu sleep |
| Crash, force kill, listrik mati | Pulihkan checkpoint terakhir sebagai paused |
| Scene OpenGL gagal atau dibuat ulang | Sesi/controller/data tetap ada; tampilkan error scene |

Simpan checkpoint running setiap 5 detik serta pada start, pause, resume, cancel, complete, dan close. Pada startup, record running dipulihkan sebagai paused pada akumulasi checkpoint terakhir. Jangan menghitung waktu saat aplikasi tertutup atau menyelesaikan sesi berdasarkan waktu kalender. Crash dapat kehilangan sekitar satu interval checkpoint ditambah ketidakpastian I/O/sistem; dokumentasikan batas ini.

Pada Windows, tangani notifikasi daya melalui native event filter dan WM_POWERBROADCAST untuk suspend/resume. Monotonic clock saja tidak mengecualikan sleep. Proses pemulihan harus dijalankan sebelum evaluasi completion. Jika notifikasi suspend tidak sempat tercatat, gunakan checkpoint terakhir secara konservatif. Verifikasi pada perangkat Windows target dan catat keterbatasan notifikasi OS.

Tangani closeEvent dan jalur Keluar yang sama. Tahan penutupan sampai penyimpanan selesai, cegah close berulang, lalu keluar. Jika simpan gagal, berikan pilihan coba lagi atau kembali ke aplikasi; jangan mengandalkan destructor atau aboutToQuit sebagai satu-satunya kesempatan simpan.

## 8. Data lokal, persistensi, dan pemulihan

### 8.1 Penyimpanan

Gunakan QStandardPaths::AppDataLocation dengan organizationName dan applicationName yang stabil sejak versi awal, di subfolder data aplikasi yang dapat ditulis. Lokasi tidak bergantung pada direktori ekstraksi launcher atau current working directory. Tampilkan lokasi absolut aktual di Pengaturan dan dokumentasikan di README.

| Berkas | Fungsi |
| --- | --- |
| state.json | schema_version=2, revision, active_session_id, sesi, preferensi |
| state.backup.json | Snapshot valid sebelumnya |
| Temporary write file | Kandidat snapshot baru sebelum commit |

Schema 2 menyimpan record sesi dengan ID, snapshot rute termasuk durasi referensi, aktivitas, duration_mode (`real_flight` atau `custom`), target_ms, accumulated_active_ms, state, started_at, ended_at, pause_reason, dan is_demo. Pada sesi normal custom, target_ms menyimpan target custom dan snapshot rute tetap menyimpan durasi referensi aslinya. Mode dan target sesi aktif tidak boleh berubah saat recovery. Preferensi hanya mencakup auto_rotate dan lighting_mode; mode custom tidak menjadi default booking baru. Validasi schema, nilai, hubungan sesi aktif, status, ID, dan batas target sebelum memakai data.

LocalStore adalah satu-satunya akses persistensi. Serialisasikan write agar checkpoint dan aksi pengguna tidak saling menimpa. Bila memakai worker I/O, gunakan snapshot immutable dan revision; jangan menulis revision lama setelah yang baru.

Gunakan QJsonDocument dan QSaveFile untuk commit atomik di direktori yang sama. Matikan direct-write fallback. Periksa hasil write dan commit. Pertahankan backup valid terakhir tanpa menghancurkannya bila commit gagal. Atomic commit mengurangi risiko file setengah tertulis, tetapi bukan jaminan terhadap kerusakan perangkat atau listrik mati.

### 8.2 Startup dan recovery

- Jika file utama valid, muat profil dan state.
- Jika file utama rusak dan backup valid, pulihkan backup serta beri notifikasi.
- Jika keduanya rusak, pertahankan file untuk diagnosis dan minta keputusan sebelum reset; jangan reset diam-diam.
- Jika schema lebih baru dari versi aplikasi, tolak load dan write, pertahankan file tanpa perubahan, lalu tampilkan pesan kompatibilitas yang jelas.
- Schema 1 dimigrasikan ke schema 2 setelah membuat backup: semua sesi lama dipetakan ke duration_mode real_flight; sesi non-demo mempertahankan target serta referensi rute lama, sedangkan sesi demo mempertahankan referensi rute dan memakai is_demo=true serta target 60 detik. Schema 1 tidak mengandung sesi custom.
- Record running saat startup menjadi paused pada checkpoint terakhir.
- Setelah migrasi tervalidasi, tulis schema_version=2 secara atomik dan pertahankan backup schema 1.
- Update executable dengan identity yang sama menemukan profil lama.

### 8.3 Backup dan data portabel

Memindahkan executable saja ke komputer lain memulai profil lokal komputer tersebut. Perpindahan progres dilakukan dengan menyalin folder data lokal; versi ini tidak menyediakan UI ekspor/impor backup. Tidak ada sinkronisasi jaringan.

## 9. Arsitektur aplikasi dan scene OpenGL

### 9.1 Komponen

Baseline C++17 dan rilis stabil Qt 6 Widgets yang kompatibel dengan toolchain Windows terpilih. Pin dan catat versi persis Qt, Assimp, dan dependency build. Modul awal: MainWindow, SessionController, LocalStore, RouteCatalog, FlightSceneWidget, dan ModelLoader. Komunikasi internal menggunakan method dan Qt signals/slots, tanpa REST, database server, atau backend HTTP. UI menerima state dari SessionController; renderer membaca snapshot read-only yang sama dan tidak mengubah sesi/progres.

Gunakan QLockFile untuk satu proses penulis per profil. QLocalServer/QLocalSocket boleh mengaktifkan jendela proses yang sudah berjalan. Proses kedua tidak boleh menulis data profil.

### 9.2 Context dan draw

Scene utama memakai QOpenGLWidget, desktop OpenGL 3.3 Core, GLSL 330, QOpenGLFunctions_3_3_Core, dan pemanggilan API OpenGL langsung. Sebelum widget dibuat, minta QSurfaceFormat yang sesuai. Saat context tersedia, periksa versi, profile, dan isOpenGLES; catat vendor, renderer, versi OpenGL, dan GLSL. OpenGL ES atau desktop OpenGL di bawah 3.3 tidak memenuhi baseline.

| Tahap | Kewajiban |
| --- | --- |
| initializeGL | Inisialisasi fungsi GL, depth testing, shader, VAO, VBO, EBO, tekstur |
| resizeGL | Perbarui viewport, aspect ratio, dan projection matrix |
| paintGL | Bersihkan color/depth buffer, set uniform, gambar Bumi, pesawat, marker, dan rute |
| Draw | Panggil glDrawElements atau glDrawArrays untuk geometri scene |
| Cleanup | Hapus resource GPU saat context yang benar current; tangani context recreation |

Shader GLSL menerapkan transformasi model/view/projection, texture sampling, dan pencahayaan sederhana. Jangan membuat buffer, texture, atau shader sebelum context tersedia. Operasi OpenGL dilakukan ketika context sesuai current.

### 9.3 Aset, geometri, dan lintasan

- Bumi berupa sphere bertekstur; mesh boleh prosedural atau impor.
- Pesawat berupa model 3D impor, baseline GLB tanpa kompresi khusus. ModelLoader membaca byte resource Qt dan memakai Assimp untuk membaca mesh, indeks, normal, UV, material, dan tekstur embedded yang diperlukan.
- Model pesawat utama adalah Twin-Jet Airliner v1 LOD1 yang dipilih pengguna, dipublikasikan oleh [Tevy](https://tevy.dev/models/narrowbody-airliner) dan dinyatakan berlisensi [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Gunakan Tevy sebagai sumber/publisher; jangan mengarang atribusi personal. Catat link sumber, checksum, dan adaptasi pada handoff aset.
- Build final memuat dan merender model impor nyata; screenshot/sprite bukan pemenuhan.
- Normalisasi skala/orientasi pesawat agar arah depan sesuai lintasan. PBR penuh tidak diwajibkan.
- GLB tidak bergantung URL luar, Draco, KTX2, atau decoder yang tidak dibundel.
- Cantumkan sumber/publisher, lisensi, dan modifikasi aset; jangan mengarang atribusi personal yang tidak diberikan oleh sumber.
- Aset fallback geometris boleh dipakai saat development, tetapi bukan pengganti model impor pada acceptance final.

Konversi latitude/longitude airport ke titik sphere dengan konvensi sumbu terdokumentasi. Selaraskan orientasi mesh dan offset UV tekstur. Verifikasi Jakarta, Denpasar, Surabaya, dan Singapura secara visual. Lintasan great-circle diinterpolasi antara arah unit sphere dan dinaikkan dari permukaan. Pesawat mengikuti posisi 0%, 50%, dan 100%, tangent lintasan, serta arah atas lokal. Tangani rute degenerat tanpa pembagian nol.

Kamera menyediakan orbit/rotate, zoom terbatas wajar, dan reset. Siang/malam mengubah pencahayaan visual tanpa data astronomi/cuaca live. Simpan auto_rotate dan lighting_mode. Kamera, marker, lintasan, dan pesawat memakai parent transform konsisten.

### 9.4 Performa dan error render

Target awal minimal 30 FPS pada perangkat demo Windows 1280 × 720; dokumentasikan perangkat dan metode pengukuran. Repaint dapat dihentikan saat minimized, tetapi timer fokus tetap berjalan. Pemuatan aset tidak boleh memblokir event loop lama; jika worker dipakai, operasi GPU tetap pada context yang benar.

Jika context, shader, atau model gagal, tampilkan error yang menjelaskan kegagalan dan kebutuhan tindakan. Kontrol sesi dan data tetap dapat diakses jika memungkinkan. Error scene adalah kegagalan acceptance scene final, bukan bukti render berhasil. Semua resource memakai path Qt Resource System atau path aplikasi yang tidak tergantung current working directory.

## 10. Offline dan paket Windows

### 10.1 Syarat offline

Paket membundel aplikasi native, Qt runtime yang dibutuhkan, Assimp, plugin Windows, model, tekstur, shader, font, ikon, katalog rute, dan resource lokal. Semua layar dan fitur versi ini berfungsi tanpa internet sejak first launch, termasuk Credits, Riwayat, Pengaturan, recovery, dan Mode Demo. Tidak ada aktivasi, login online, telemetry, CDN, API, atau unduh aset saat runtime.

Internet boleh digunakan developer untuk mengambil dependency, menyiapkan aset, dan verifikasi katalog. Resource final berjalan lokal. Paket tidak perlu membawa driver GPU; Windows/driver harus menyediakan desktop OpenGL 3.3. Simpan versi Qt, Assimp, toolchain, launcher, cara memperoleh dependency, dan konfigurasi build yang benar-benar dipakai.

### 10.2 Satu file distribusi

Pengguna menerima satu file FlightTimer.exe yang membuka aplikasi tanpa instalasi dependency developer. Baseline menggunakan portable launcher: ekstrak deployment native ke direktori sementara, jalankan FlightTimerApp.exe, tunggu proses berakhir, lalu bersihkan resource sementara sesuai kemampuan launcher. Progres ada di AppDataLocation stabil dan tidak dihapus saat temporary deployment dibersihkan.

windeployqt menghasilkan folder deployment, bukan otomatis satu executable. Build menambahkan launcher portable yang dipilih dan dipin, dengan konfigurasi serta lisensi tercatat. Launcher tidak memerlukan admin, instalasi online, atau pengunduhan runtime. Peluncuran kedua harus diteruskan dengan benar sementara lock profil dipegang proses native aktif.

### 10.3 Build dan bukti distribusi

- Build Release x64 memakai toolchain Qt/Assimp yang konsisten. Baseline kit Qt MSVC x64; jangan campur library MSVC dan MinGW.
- Jalankan windeployqt pada executable native.
- Tambahkan dependency non-Qt termasuk Assimp dan compiler runtime yang diperlukan; verifikasi terpisah.
- Sertakan plugin platform, resource, dan lisensi yang relevan.
- Pertahankan dynamic linking Qt pada baseline. Build Qt statis bukan baseline dan memerlukan konfigurasi serta peninjauan lisensi terpisah.
- Uji launcher pada path yang berubah, termasuk spasi dan karakter non-ASCII.
- Catat SHA-256 file distribusi final, status code signing, dan hasil buka yang benar-benar diuji.
- Folder deployment native boleh disimpan sebagai artefak diagnosis, tetapi tidak menggantikan satu file distribusi final.

Uji pada Windows 10/11 x64 yang cocok dengan versi Qt, tanpa Qt SDK, compiler, database, atau dependency developer. Catat OS, GPU, driver, context OpenGL aktual, dan toolchain. Jalankan first launch offline dari lokasi berbeda dan verifikasi plugin, shader, model, tekstur, timer, penyimpanan, close/reopen, peluncuran kedua, serta perilaku sleep/resume. Target paket belum lulus sebelum portable launcher dibuat dan diuji pada Windows offline. Jika build atau uji belum dilakukan, laporkan status belum dilakukan; jangan menyatakan lulus.

## 11. Statistik

| Metrik | Definisi |
| --- | --- |
| Total waktu fokus | Akumulasi waktu aktif sesi completed dan cancelled normal |
| Penerbangan selesai | Jumlah sesi completed normal |
| Kota dikunjungi | Tujuan unik dari sesi completed normal |
| Jarak terkumpul | Jumlah jarak rute dari sesi completed normal |

Waktu parsial sesi cancelled masuk total waktu fokus. Kota dan jarak penuh hanya bertambah saat completed. Statistik dihitung dari record sesi, sehingga hasil konsisten setelah reload. Sesi custom adalah sesi normal dan masuk agregasi ini; semua statistik normal mengecualikan is_demo.

## 12. Kontrak internal dan error aplikasi

| Operasi/signal | Tanggung jawab |
| --- | --- |
| getAppState | Profil, sesi aktif, preferensi |
| listRoutes | Katalog statis lokal |
| startSession | Validasi route ID, aktivitas, duration_mode, target custom 1–1440 menit, dan aturan demo; membuat sesi |
| pauseSession / resumeSession | Transisi sesi aktif yang sah |
| cancelSession | Pembatalan setelah konfirmasi |
| listHistory / getStats | Riwayat dan agregasi |
| updatePreferences | Menyimpan preferensi lokal |
| revealDataFolder | Membuka folder data lokal |
| sessionStateChanged | Snapshot timer/state |
| persistenceResult / appError | Hasil simpan dan error yang dapat ditampilkan |

Controller memvalidasi route ID, payload, dan transisi. UI/renderer tidak mengedit record sesi atau file langsung. Tombol dapat dinonaktifkan saat proses berlangsung, namun controller tetap menolak aksi ganda/tidak sah. Preview tidak membuat sesi. Error scene tidak mengubah riwayat atau menyelesaikan sesi. Error simpan, pemulihan checkpoint, dan error OpenGL/model memiliki pesan Indonesia yang ringkas dan dapat ditindaklanjuti.

## 13. Acceptance criteria

Acceptance tetap terdiri dari 29 skenario. Kelulusan hanya dapat dicatat berdasarkan hasil yang benar-benar diperiksa; PRD ini sendiri tidak menyatakan build atau pengujian telah lulus.

| ID | Skenario | Hasil lulus |
| --- | --- | --- |
| AC-01 | First launch offline dan beranda | FlightTimer.exe membuka profil lokal otomatis; beranda menampilkan scene penuh, navigasi ramping, booking ringkas, tanpa statistik inline, dan tanpa koneksi |
| AC-02 | Paket mandiri | Mesin Windows uji menjalankan paket tanpa Qt SDK, compiler, database, atau API luar |
| AC-03 | Aset lokal | Bumi, pesawat, shader, font, ikon, dan katalog tampil tanpa jaringan |
| AC-04 | OpenGL langsung | Context desktop OpenGL minimal 3.3 Core terverifikasi dan draw call OpenGL tersedia pada renderer |
| AC-05 | Model impor | Minimal model pesawat GLB impor benar-benar tampil sebagai mesh 3D melalui OpenGL |
| AC-06 | Konsep grafis | Texture mapping, transformasi, pencahayaan, kamera perspektif, dan animasi dapat ditunjukkan pada demo dan kode |
| AC-07 | Booking/pilih rute | Asal/tujuan dibatasi katalog; booking baru default ke mode Asli; mode Custom menerima bilangan bulat 1–1440 menit dengan nilai awal input 25 menit; nilai edit bertahan saat berganti mode selama aplikasi berjalan; booking dan boarding pass menampilkan satu target di bawah label Durasi penerbangan; aktivitas kosong/panjang terjaga; teks durasi minimal 18 px |
| AC-08 | Durasi panjang dan pemulihan target | Timer mendukung rute lebih dari 6 jam dan custom hingga 1440 menit dengan HH:MM:SS; mode, target, dan metadata referensi custom tersimpan serta pulih sama; target aktif tidak dapat diedit; posisi pesawat memakai active_ms/target_ms |
| AC-09 | Start berulang | Klik ganda atau retry menghasilkan satu sesi aktif |
| AC-10 | Progres scene | Pesawat berada pada titik awal, tengah, dan tujuan pada progress 0%, 50%, dan 100% |
| AC-11 | Kamera dan cahaya | Rotate, zoom, reset, serta siang/malam bekerja tanpa mengubah waktu aktif |
| AC-12 | Pause/resume | Waktu paused tidak dihitung dan posisi pesawat ikut berhenti |
| AC-13 | Minimize dan pindah program | Sesi tetap berjalan dan UI kembali dengan progres yang benar |
| AC-14 | Close/reopen | Menutup ketika running menyimpan paused; pembukaan berikut menunggu Lanjutkan |
| AC-15 | Force kill/restart | Sesi dipulihkan paused dari checkpoint tanpa menghitung waktu aplikasi tertutup |
| AC-16 | Sleep/resume | Sleep tidak membuat progres melonjak atau sesi selesai; resume tetap paused |
| AC-17 | Perubahan jam Windows | Perubahan jam kalender tidak mengubah akumulasi fokus |
| AC-18 | Complete/cancel dan Kedatangan | Hasil tersimpan sekali; custom terhitung sebagai normal; status selesai, durasi aktual, dan Sesi Baru aktif menunjukkan penyimpanan sukses tanpa pesan sukses persisten; kegagalan memberi status belum tersimpan dan retry; layar Kedatangan dan statistik sesuai definisi; pembatalan terkonfirmasi |
| AC-19 | Gagal simpan | UI menyatakan gagal, salinan valid bertahan, retry menjaga konsistensi, dan close tidak menghilangkan status error |
| AC-20 | Backup recovery | File rusak ditangani melalui backup valid atau keputusan pemulihan tanpa reset diam-diam |
| AC-21 | Single instance | Exe kedua mengaktifkan jendela lama tanpa dua proses menulis profil |
| AC-22 | Mode demo | Field Durasi penerbangan menampilkan target 60 detik dengan indikator Mode Demo; sesi tidak menambah statistik normal |
| AC-23 | Paket final | Satu file distribusi berhasil mengekstrak, menjalankan, dan memuat semua dependency pada Windows offline |
| AC-24 | Pembaruan executable | Versi baru dengan identity sama menemukan riwayat lokal lama |
| AC-25 | GPU/render tidak kompatibel | Aplikasi menjelaskan kebutuhan OpenGL atau kegagalan scene tanpa menyatakan render berhasil; kontrol sesi tetap terjaga bila memungkinkan |
| AC-26 | Performa dan ukuran UI | Minimal 30 FPS pada perangkat demo dan kondisi pengukuran tercatat; layout diperiksa pada 1024 × 640 dan 1280 × 720 tanpa overlap/clipping; navigasi keyboard dan fokus terlihat |
| AC-27 | Akses Credits | Credits dapat dibuka dari beranda sebelum sesi; empat nama/NIM final tampil tanpa placeholder/terpotong dan dapat dinavigasi dengan keyboard |
| AC-28 | Standalone menyeluruh | Semua layar/fitur versi tugas termasuk Credits berfungsi pada first launch offline tanpa internet/unduhan |
| AC-29 | Credits selama sesi | Membuka/menutup Credits mempertahankan state dan progres sesi sesuai aturan timer |

Acceptance timer mencakup pengujian state dengan Qt Test atau runner C++ setara, clock monotonic terkontrol untuk sesi panjang, pemulihan checkpoint, aksi berulang, kegagalan simpan, dan perubahan jam. Verifikasi sleep/resume, renderer, dan paket memerlukan smoke test pada Windows target. Catat semua hasil nyata dan skenario yang belum diuji. Build yang hanya jalan di mesin developer tidak memenuhi AC-02 maupun AC-23.

## 14. Implementasi, serah terima, dan status

Urutan kerja yang disarankan:

1. Skeleton C++17, Qt Widgets, CMake; buktikan context desktop OpenGL 3.3 dan draw call di Windows target.
2. LocalStore, identitas profil, single-instance, SessionController, checkpoint, pause/resume, dan close/reopen.
3. Import GLB dengan Assimp, render globe bertekstur, shader, cahaya, kamera, dan lintasan OpenGL.
4. Hubungkan katalog, preview, transformasi pesawat, dan timer dari satu snapshot state.
5. Implementasikan ulang UI/UX v5.1: beranda scene penuh, booking durasi penerbangan asli/custom, kartu tujuan, boarding pass kontras, penerbangan ringkas, Kedatangan, Riwayat, Pengaturan, Credits, dan demo.
6. Lengkapi error/recovery, notifikasi daya Windows, dan verifikasi terarah.
7. Buat deployment windeployqt, gabungkan dependency, bungkus portable launcher menjadi FlightTimer.exe, lalu uji offline pada Windows.

Handoff meliputi source, CMake, versi dependency/toolchain, konfigurasi packaging, model dan lisensi, shader, katalog dan sumber, data Credits, instruksi build, lokasi data, format backup, hasil uji, dan executable final jika benar-benar dibangun.

README menjelaskan cara menjalankan, kebutuhan GPU/driver, penggunaan model impor, bagian OpenGL, pause saat keluar/sleep, lokasi progres, pemindahan data, dan prosedur demo. Jelaskan penggunaan AI untuk agentic development sesuai tugas serta bagian implementasi yang diverifikasi tim. Jika executable belum dibangun, launcher belum selesai, atau paket belum diuji Windows, laporkan secara eksplisit.

## 15. Referensi visual dan teknis

### 15.1 Arah desain

Referensi utama adalah tampilan gelap FocusFlight yang dipilih pengguna, diamati melalui materi publik resmi berupa demo dan screenshot. Adaptasi Flight Timer adalah redesign desktop original dengan scene penuh dan kebutuhan produk ini. Tidak menyalin source code atau aset proprietary. Referensi visual tidak membawa dependensi Apple Maps.

Catatan cakupan riset: materi listing yang dirujuk dicatat sebagai “Designed for iPad”; tampilan dan perilaku aplikasi native macOS tidak diverifikasi dalam riset ini. Referensi dipakai sebagai bahasa visual dari materi publik, bukan klaim kompatibilitas macOS.

- [FocusFlight — listing resmi App Store](https://apps.apple.com/us/app/focusflight-deepfocus-timer/id6648771147).

### 15.2 Durasi rute

- [Garuda Indonesia, penerbangan ke Surabaya](https://www.garuda-indonesia.com/flights/id-id/penerbangan-ke-surabaya).
- [Singapore Airlines, Jakarta ke Singapura](https://www.singaporeair.com/my/en/plan-travel/destinations/flights-from-jakarta-to-singapore/).
- [Singapore Airlines, Singapura ke Jepang](https://www.singaporeair.com/sg/en/plan-travel/destinations/flights-from-singapore-to-japan/).

### 15.3 Model pesawat

- [Tevy — Twin-Jet Airliner](https://tevy.dev/models/narrowbody-airliner), sumber/publisher model terpilih dan deklarasi lisensi CC0 1.0.
- [Tevy — pinned v1 LOD1 GLB](https://tevy.dev/models/narrowbody-airliner/v1/lod1.glb).
- [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/).

### 15.4 Dokumentasi teknis

- [Qt QOpenGLWidget](https://doc.qt.io/qt-6/qopenglwidget.html).
- [Qt QOpenGLFunctions_3_3_Core](https://doc.qt.io/qt-6/qopenglfunctions-3-3-core.html).
- [Qt QSurfaceFormat](https://doc.qt.io/qt-6/qsurfaceformat.html).
- [Qt QElapsedTimer](https://doc.qt.io/qt-6/qelapsedtimer.html).
- [Qt QSaveFile](https://doc.qt.io/qt-6/qsavefile.html).
- [Qt QStandardPaths](https://doc.qt.io/qt-6/qstandardpaths.html).
- [Qt Resource System](https://doc.qt.io/qt-6/resources.html).
- [Qt Windows deployment / windeployqt](https://doc.qt.io/qt-6/windows-deployment.html).
- [Assimp](https://github.com/assimp/assimp).
- [Windows WM_POWERBROADCAST](https://learn.microsoft.com/en-us/windows/win32/power/wm-powerbroadcast).

Versi library dan tool packaging yang dipakai wajib dicatat saat implementasi. URL sumber durasi merupakan metadata lokal; aplikasi final menjalankan seluruh fitur dari resource yang dibundel.

