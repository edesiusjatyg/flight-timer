# PRD Flight Timer

Versi 2.1, 1 Desember 2026  
Target siap digunakan untuk tugas kampus pada 2 Desember 2026  
Status spesifikasi implementasi berdasarkan interview pengguna

## 1. Ringkasan

Flight Timer adalah aplikasi web produktivitas bertema perjalanan pesawat. Pengguna login, memilih rute penerbangan, lalu menjalankan sesi fokus sepanjang durasi referensi penerbangan nyata pada rute tersebut. Globe Bumi dan pesawat 3D memperlihatkan progres perjalanan. Sesi yang ditinggalkan karena aplikasi ditutup otomatis dijeda, kemudian dapat dilanjutkan. Riwayat dan progres tersimpan pada akun melalui PostgreSQL.

Desain pada Google Stitch yang ditampilkan dalam presentasi merupakan referensi visual. Pengembangan dimulai dari awal. Tujuan versi ini adalah aplikasi fungsional untuk demonstrasi dan penggunaan tugas kampus.

Dokumen ini menggantikan keputusan dan default PRD 11 November 2026. Perubahan utamanya adalah kebebasan framework, durasi berdasarkan rute penerbangan nyata, dan auto-pause ketika aplikasi ditutup.

## 2. Keputusan pengguna

| Area | Keputusan |
| --- | --- |
| Tujuan | Aplikasi lengkap siap pakai untuk tugas kampus |
| Kondisi awal | Screenshot berasal dari hasil generate Google Stitch |
| Deadline | Besok, ditafsirkan 2 Desember 2026 dari tanggal interview |
| Platform | Arah awal web, diwujudkan sebagai web responsif |
| Teknologi | Bebas menggunakan modern frameworks |
| Visual | Bumi dan pesawat 3D |
| Akun | Login username dan password dengan penyimpanan server |
| Database | PostgreSQL. Pengguna berencana menyiapkan database di Xata |
| Deployment aplikasi | Vercel, dengan PostgreSQL/Xata sebagai database eksternal |
| Durasi fokus | Ditentukan oleh durasi penerbangan nyata untuk rute yang dipilih |
| Penutupan aplikasi | Sesi otomatis paused |
| Pengembangan berikutnya | Langganan dan pemblokiran distraksi ditunda |

## 3. Default implementasi yang ditetapkan dalam PRD

Untuk mengejar deadline, agent memakai keputusan kerja berikut. Ini merupakan pilihan penyusun PRD yang dapat diubah bila ada kebutuhan proyek yang lebih kuat.

- Web responsif dengan Next.js App Router, TypeScript, React, dan Tailwind CSS.
- Scene memakai Three.js melalui React Three Fiber dan Drei, termasuk OrbitControls dan pemuatan aset glTF.
- Backend memakai Next.js Route Handlers pada runtime Node.js.
- Akses PostgreSQL memakai Drizzle ORM dan node-postgres. Kredensial di DATABASE_URL, koneksi mengikuti pengaturan TLS penyedia.
- Autentikasi memakai password hash Argon2id melalui library terawat, serta opaque session token pada cookie HttpOnly. Session dan pembatasan percobaan login disimpan server-side.
- Satu aplikasi full-stack di Vercel dan satu database PostgreSQL eksternal di Xata. Frontend serta Next.js Route Handlers dideploy dalam project Vercel yang sama, dengan runtime Node.js untuk akses database dan autentikasi.
- Enam rute satu arah terkurasi menjadi katalog minimum. Jumlah rute dapat ditambah setelah alur utama selesai.
- Satu tema gelap dengan warna cyan, satu model pesawat, dan satu gaya globe bertekstur.
- Satu sesi aktif per akun. Pembukaan ulang aplikasi memulihkan sesi ke keadaan paused dan membutuhkan tindakan Lanjutkan.
- Mode demo menyediakan sesi uji 60 detik untuk presentasi, terpisah dari statistik penggunaan normal.

Pin versi dependency yang kompatibel di lockfile. Gunakan rilis stabil dan periksa kecocokan versi React dengan React Three Fiber. Seluruh scene 3D dimuat pada sisi client. Pilihan teknologi di atas merupakan spesifikasi kerja, bukan bukti bahwa implementasi sudah tersedia.

## 4. Ruang lingkup

### Wajib selesai

1. Registrasi, login, logout, dan perubahan password dengan password lama.
2. Globe Bumi bertekstur serta pesawat yang benar-benar dirender sebagai objek 3D.
3. Pemilihan rute dengan nama kota, bandara, dan durasi sebelum mulai.
4. Preview perjalanan dan boarding pass sederhana.
5. Countdown, progres perjalanan, pause, resume, pembatalan, dan penyelesaian.
6. Auto-pause dan pemulihan sesi setelah refresh, penutupan, atau koneksi terputus.
7. Ringkasan sesi, riwayat per akun, serta statistik dasar.
8. Pengaturan rotasi globe, zoom/reset kamera, dan pencahayaan siang/malam.
9. Mode demo berlabel dan deployment aplikasi dengan database persisten.

### Pengembangan setelah fitur utama

Audio ambience, suara selesai, animasi boarding tambahan, dan filter riwayat lanjutan boleh dikerjakan bila tersedia waktu. Langganan, app blocking, login sosial, email, reset password mandiri, multiplayer, leaderboard, achievement, Pomodoro berulang, cuaca langsung, dan integrasi jadwal penerbangan live masuk pengembangan berikutnya.

## 5. Alur penggunaan

### Pengguna baru

1. Buka halaman autentikasi dan pilih Daftar.
2. Isi username, password, dan konfirmasi password.
3. Masuk ke beranda dengan globe 3D dan tombol Mulai Perjalanan.
4. Pilih kota/bandara asal, kemudian pilih rute tujuan yang tersedia.
5. Baca durasi yang sudah ditentukan katalog dan isi label aktivitas opsional.
6. Periksa boarding pass, kemudian tekan Mulai Penerbangan.
7. Server membuat satu sesi dan mengembalikan status awal. Countdown serta pesawat mulai bergerak.
8. Pengguna dapat menjeda, melanjutkan, atau mengakhiri sesi melalui konfirmasi.
9. Saat waktu aktif memenuhi durasi rute, sesi selesai dan tampilkan ringkasan pendaratan.
10. Pengguna membuka riwayat atau memulai penerbangan baru.

### Pengguna kembali

Login memulihkan riwayat dan progres akun. Jika ada sesi berjalan atau paused, tampilkan Lanjutkan Perjalanan dengan progres yang telah tersimpan. Membuka kembali aplikasi tidak langsung menjalankan timer. User harus menekan Lanjutkan.

### Halaman dan komponen

| Bagian | Isi |
| --- | --- |
| Login/Daftar | Form akun dan validasi |
| Beranda | Globe utama, Mulai Perjalanan, akses riwayat dan akun |
| Pemilihan rute | Kota asal, daftar tujuan tersedia, durasi, label aktivitas, preview rute |
| Boarding pass | Asal, tujuan, durasi, aktivitas, tombol mulai |
| In-flight | Globe, pesawat, rute, countdown, progres, estimasi selesai, Jeda/Lanjutkan dan Akhiri Sesi |
| Mendarat | Durasi fokus, jarak rute, progres 100%, aksi berikutnya |
| Riwayat dan statistik | Daftar sesi, status, ringkasan progres |
| Pengaturan | Password, rotasi, pencahayaan, reset kamera, logout |

Panel dan modal boleh menggabungkan beberapa bagian dalam satu halaman. Pada desktop gunakan ruang horizontal, pada ponsel tempatkan kontrol utama sebagai panel bawah seperti referensi Stitch.

## 6. Rute dan durasi penerbangan nyata

Katalog menyimpan satu nilai durasi referensi per rute berarah. Nilai tersebut berasal dari durasi terbitan maskapai yang dicatat bersama URL sumber dan tanggal verifikasi. Durasi nyata dapat berbeda menurut jadwal, arah, dan kondisi operasional. UI menjelaskan bahwa nilai tersebut adalah durasi penerbangan referensi.

Durasi fokus sama dengan durasi referensi, dengan rasio waktu 1 banding 1. Pengguna memilih rute setelah melihat durasi tersebut. Sesi panjang dapat dijalankan bertahap melalui pause dan resume. Waktu pause menunda waktu tiba sesi.

### Katalog awal yang disarankan

Nilai di bawah adalah pilihan representatif dari keterangan resmi maskapai yang ditelusuri saat penyusunan PRD. Untuk sumber yang memberikan rentang, dipilih nilai dalam rentang tersebut. Seed harus mencatat pilihan tersebut secara eksplisit sebagai durasi referensi.

| Asal | Tujuan | Durasi referensi | Dasar sumber |
| --- | --- | --- | --- |
| Jakarta CGK | Surabaya SUB | 95 menit | Garuda menyebut rata-rata sekitar 1 jam 35 menit |
| Denpasar DPS | Surabaya SUB | 75 menit | Garuda menyebut rata-rata sekitar 1 jam 15 menit |
| Jakarta CGK | Singapura SIN | 105 menit | Singapore Airlines menyebut sekitar 1 jam 45 menit sampai 2 jam 5 menit |
| Singapura SIN | Osaka KIX | 380 menit | Singapore Airlines menyebut sekitar 6 jam 20 menit sampai 6 jam 30 menit |
| Singapura SIN | Nagoya NGO | 400 menit | Singapore Airlines menyebut sekitar 6 jam 40 menit |
| Singapura SIN | Fukuoka FUK | 360 menit | Singapore Airlines menyebut sekitar 6 jam |

Sumber durasi terdapat pada bagian referensi. Koordinat airport harus diverifikasi dari dataset bandara yang sumber dan izinnya tercatat dalam repository. Nama kota, kode IATA, negara, koordinat, dan zona waktu menjadi data airport. Rute balik ditambahkan sebagai data tersendiri dengan verifikasi durasi tersendiri.

Ketentuan tampilan dan perhitungan:

- Pilihan tujuan dibatasi oleh rute yang ada untuk asal tersebut.
- Durasi tidak dapat diedit pengguna dalam mode normal.
- Format durasi mendukung jam dan menit, sedangkan countdown mendukung HH:MM:SS.
- Sesi menyimpan snapshot durasi dan data rute saat mulai agar perubahan katalog menjaga konsistensi riwayat.
- Estimasi waktu selesai memakai waktu sekarang ditambah sisa waktu aktif. Saat paused, tampilkan sisa durasi dan status paused.
- Waktu selesai ditampilkan dalam zona waktu browser. Durasi disimpan sebagai jumlah detik/milidetik sehingga perubahan zona waktu tidak mengubah timer.
- Jarak yang ditampilkan adalah jarak great-circle antarkoordinat airport dalam kilometer. Labelnya “Jarak rute”.
- Model rute di globe memakai busur great-circle yang terangkat di atas bola. Ini adalah visualisasi koneksi antarkota, dengan progres posisi mengikuti waktu aktif.

## 7. Visualisasi 3D dan interaksi

- Bumi merupakan mesh sphere 3D bertekstur, dengan normal permukaan dan pencahayaan yang memberikan kedalaman.
- Pesawat memakai model 3D glTF/GLB. Gunakan model ringan dengan lisensi yang mengizinkan penggunaan dan atribusi yang tercatat. Model geometris sederhana yang dibuat sendiri boleh menjadi fallback fungsional.
- Globe dan pesawat harus berupa scene interaktif. Screenshot Stitch hanya menjadi acuan desain.
- Marker airport berada pada permukaan yang tepat. Verifikasi Jakarta, Denpasar, Surabaya, dan Singapura secara visual agar tekstur dan konversi koordinat selaras.
- Garis rute berada di luar sphere, pesawat mengikuti lintasan dan orientasi arah gerak.
- Pada progres 0% pesawat berada di asal, 50% di tengah lintasan, dan 100% di tujuan.
- Rotate dan zoom memiliki batas yang menjaga objek tetap terlihat. Sediakan reset kamera.
- Pengguna dapat mengaktifkan/mematikan rotasi otomatis serta mengganti mode pencahayaan siang/malam.
- Pencahayaan siang/malam pada MVP merupakan pilihan visual pengguna.
- Progres timer tidak bergantung pada frame rate. Setiap frame mengambil progres dari state sesi yang sama dengan countdown.
- UI memberi indikator loading aset, pesan error grafis, dan kontrol sesi yang tetap dapat digunakan ketika rendering bermasalah.
- Turunkan kualitas tekstur, pixel ratio, dan efek visual pada perangkat lemah. Target awal 30 FPS pada laptop demonstrasi.

## 8. State sesi dan pencatatan waktu

| State | Makna | Aksi |
| --- | --- | --- |
| Draft | Preview lokal sebelum mulai | Ubah rute atau mulai |
| Running | Timer aktif dengan kepemilikan run yang sah | Heartbeat, pause, cancel, complete |
| Paused | Waktu aktif dibekukan | Resume atau cancel |
| Completed | Durasi target tercapai dan tersimpan | Lihat ringkasan |
| Cancelled | Pengguna menghentikan sesi lebih awal | Lihat riwayat |

Waktu aktif tersimpan sebagai accumulated_active_ms. Saat running, UI menambahkan waktu monotonic sejak snapshot server terakhir untuk menampilkan countdown yang halus. Server menghitung dan memvalidasi akumulasi menggunakan waktu server. Perubahan jam perangkat tidak boleh mengubah hasil sesi.

Completed dan cancelled bersifat final. Retry menyajikan hasil final yang sama. Nilai waktu aktif selalu dibatasi pada rentang nol sampai target durasi.

### Auto-pause dan checkpoint

Browser dapat berhenti tanpa mengirim event penutupan. Implementasi menggunakan sinyal lifecycle sebagai jalur cepat dan checkpoint server sebagai pemulihan.

1. Selama running, client mengirim heartbeat setiap 15 detik. Server menyimpan akumulasi waktu dan waktu checkpoint terakhir.
2. Pada pagehide/navigation keluar aplikasi, client membekukan state lokal dan mencoba mengirim pause melalui sendBeacon atau fetch keepalive ke endpoint terautentikasi.
3. Perubahan visibility ke hidden mengirim checkpoint. Pengguna boleh mengerjakan tugas di tab atau aplikasi lain selama halaman timer tetap hidup dan heartbeat berjalan.
4. Jika koneksi hilang, UI segera menjeda sesi lokal dan menjelaskan perlunya tersambung kembali untuk melanjutkan.
5. Jika server tidak menerima heartbeat selama 120 detik, sesi dianggap kehilangan koneksi. Pada request berikutnya, server menetapkannya paused pada checkpoint terakhir yang diterima.
6. Saat aplikasi dimuat ulang atau dibuka pada perangkat lain, pemulihan sesi menetapkan sesi aktif menjadi paused pada checkpoint terakhir, mengambil alih kepemilikan kontrol, dan menampilkan tombol Lanjutkan.
7. Resume eksplisit menerbitkan run_id baru. Request dari run_id sebelumnya ditolak dan client lama menampilkan sesi telah dijeda/dibuka di tempat lain.
8. Background throttling yang menghentikan heartbeat melebihi batas 120 detik dapat memicu pause pemulihan. Tampilkan alasan pause agar pengguna memahami yang terjadi.

Dalam penutupan normal, sinyal pause menyimpan akhir segmen. Jika sinyal gagal, pemulihan memakai checkpoint terakhir. Pada heartbeat normal, waktu yang belum tersimpan dapat mencapai sekitar 15 detik ditambah keterlambatan jaringan. Crash dan koneksi buruk dapat menambah ketidakpastian tersebut. UI tidak menjanjikan presisi penutupan yang tidak dapat dipastikan browser.

### Aturan server agar sesi tertutup tidak selesai sendiri

- Akumulasi bertambah ketika server menerima heartbeat/control yang sah dari run_id saat ini dalam batas toleransi 120 detik.
- Jika jeda sejak checkpoint terakhir melewati batas tersebut, server membekukan waktu di checkpoint terakhir dan mengembalikan paused.
- Membuka ulang aplikasi selalu memulihkan ke paused melalui prosedur bootstrap, termasuk ketika timeout belum tercapai.
- Periksa kepemilikan, versi, dan status dengan transaksi database sebelum menambah waktu.
- Request heartbeat membawa nomor urut. Heartbeat duplikat atau terlambat tidak menambah akumulasi kembali.
- Sesi selesai hanya ketika heartbeat/finalize sah mengonfirmasi waktu aktif sudah memenuhi target. Endpoint riwayat tidak menyimpulkan completed hanya dari selisih waktu dinding sejak mulai.
- UI yang sudah mencapai nol menunggu konfirmasi penyelesaian server sebelum menampilkan keberhasilan tersimpan. Kegagalan koneksi menampilkan status pemulihan/sinkronisasi.
- Pada pause atau cancel, server menerima penyelesaian lebih dahulu bila waktu aktif yang tervalidasi sudah mencapai target.

Status expired dapat direkonsiliasi saat API dibaca atau diubah. MVP tidak membutuhkan proses background per detik. Membuka aplikasi di tab/perangkat baru dapat menjeda tab sebelumnya, sesuai kebijakan satu pengendali sesi pada versi ini.

## 9. Akun dan penyimpanan

- Registrasi memakai username 3–24 karakter, huruf/angka/underscore, unik tanpa membedakan kapitalisasi.
- Password 8–128 karakter, mendukung paste dan password manager, serta tidak ditampilkan kembali.
- Login gagal memakai pesan umum “Username atau password salah”.
- Cookie autentikasi memakai HttpOnly, Secure pada production, dan SameSite. Token acak disimpan sebagai hash dalam database.
- Semua API akun dan sesi memeriksa otorisasi berdasarkan akun dari cookie.
- Mutasi memakai validasi origin/CSRF yang sesuai. Pause melalui beacon memiliki validasi yang sama.
- Ganti password membutuhkan password lama, kemudian mencabut sesi autentikasi lain.
- Logout menjeda focus session yang dikendalikan dan mencabut sesi autentikasi browser.
- Reset password mandiri ditunda. Pengaturan menjelaskan keterbatasan ini dengan singkat.
- Database dipakai melalui server. DATABASE_URL tidak muncul pada bundle client atau variabel NEXT_PUBLIC.
- Retry start/resume/cancel memakai idempotency key dan versi state. Database menjamin satu sesi running/paused per pengguna.

### Data minimum

| Entitas | Kolom utama |
| --- | --- |
| users | id, username, username_normalized unique, password_hash, created_at |
| auth_sessions | id, user_id, token_hash unique, expires_at, revoked_at |
| auth_attempts | key_hash, attempt_count, window_started_at, blocked_until |
| airports | id, city, country, iata unique, latitude, longitude, timezone |
| routes | id, origin_id, destination_id, duration_seconds, duration_basis, source_url, verified_at, enabled |
| focus_sessions | id, user_id, route_id, route_snapshot, activity, target_ms, accumulated_active_ms, state, run_id, run_sequence, last_checkpoint_at, lease_expires_at, version, pause_reason, started_at, ended_at, is_demo |
| request_results | user_id, request_key, operation, result_reference, created_at, unique operation key |
| preferences | user_id unique, auto_rotate, lighting_mode |

Gunakan constraint dan index yang diperlukan untuk username, token, kepemilikan riwayat, serta sesi aktif. Pilih row lock atau conditional update atomik pada perubahan state. Simpan timestamp UTC, tampilkan dalam zona waktu browser.

## 10. API minimum

Nama endpoint dapat disesuaikan dengan struktur project selama kontraknya dipertahankan.

| Operasi | Tujuan |
| --- | --- |
| POST /api/auth/register, /login, /logout | Akun dan session cookie |
| GET /api/auth/me | Identitas pengguna aktif |
| POST /api/auth/password | Ganti password |
| GET /api/routes | Katalog airport/rute dan durasi |
| POST /api/focus/bootstrap | Pulihkan dan pause sesi aktif pada pembukaan aplikasi, invalidasi run lama |
| POST /api/focus/start | Buat sesi dari route_id, aktivitas, dan idempotency key |
| GET /api/focus/current | Ambil status terkini dan rekonsiliasi timeout |
| POST /api/focus/{id}/heartbeat | Konfirmasi progres run aktif dengan sequence |
| POST /api/focus/{id}/pause, /resume | Ubah status dan kepemilikan run |
| POST /api/focus/{id}/cancel | Batalkan melalui konfirmasi pengguna |
| POST /api/focus/{id}/complete | Konfirmasi target tercapai secara tervalidasi |
| GET /api/history, /api/stats | Riwayat dan agregasi per akun |

Respons status sesi menyertakan waktu server, target, akumulasi, state, run_id bila pengguna mengendalikan, version, dan alasan pause. API mengembalikan error validasi, autentikasi, konflik versi/kepemilikan, atau koneksi dengan pesan UI yang jelas. Request client tidak menentukan sendiri user_id pemilik sesi.

## 11. Riwayat dan statistik

Riwayat diurutkan dari terbaru dan memuat aktivitas, asal/tujuan, durasi target, waktu fokus aktual, tanggal, dan status. Gunakan pagination sederhana. Sesi paused tampil pada akses Lanjutkan Perjalanan.

| Metrik | Definisi |
| --- | --- |
| Total waktu fokus | Akumulasi waktu aktif pada completed dan cancelled, tanpa sesi demo |
| Penerbangan selesai | Jumlah sesi completed normal |
| Kota tujuan dikunjungi | Airport tujuan unik dari completed normal, ditampilkan dengan nama kota |
| Jarak terkumpul | Total jarak rute completed normal |

Pembatalan menyimpan waktu fokus parsial. Kunjungan dan jarak penuh bertambah setelah completed. Statistik dihitung dari record sesi sehingga retry atau refresh menjaga hasil tetap konsisten.

## 12. Desain dan aksesibilitas

Referensi visual adalah screenshot Google Stitch pada slide 5–7 dan tema presentasi yang sudah dipilih pengguna. Gunakan latar gelap, globe dominan, warna cyan untuk aksi/progres, serta teks dengan kontras tinggi.

- Countdown dan tombol tetap terbaca di atas scene.
- Peta/globe dapat dieksplorasi tanpa mengubah progres timer.
- Semua status memiliki label teks selain warna.
- Sediakan label form, navigasi keyboard, visible focus, dan ukuran sentuh yang memadai.
- Modal pengaturan memberi durasi jelas sebelum start.
- Tampilkan loading, empty state, error, reconnect, dan pemulihan sesi.
- UI menunjukkan status simpan yang sebenarnya. Kegagalan backend tidak boleh tampil sebagai sukses tersimpan.
- Pada perangkat yang gagal membuka scene 3D, tampilkan error yang dapat dipahami serta kontrol sesi bila sesi sudah ada.

## 13. Mode demo

Mode demo dipilih secara eksplisit dan memiliki label “Mode Demo” sepanjang sesi. Pengguna dapat menjalankan perjalanan uji 60 detik untuk memperlihatkan animasi, pause/resume, dan landing saat presentasi.

Nilai route normal tetap ditampilkan sebagai referensi penerbangan. Sesi demo memakai target uji tersendiri dan is_demo=true yang divalidasi server. Demo tidak menambah statistik normal atau membuat bandara dianggap sudah dikunjungi. Riwayat demo dapat ditampilkan pada filter tersendiri. Mode normal selalu menggunakan durasi rute yang sebenarnya tercatat dalam katalog.

## 14. Acceptance criteria

| ID | Pengujian | Hasil lulus |
| --- | --- | --- |
| AC-01 | Daftar/login/logout | Akun tersimpan, username duplikat ditolak, password salah ditolak, cookie dicabut saat logout |
| AC-02 | Akses akun lain | Pengguna B tidak dapat membaca/mengubah sesi A melalui ID yang ditebak |
| AC-03 | Memilih rute | Durasi berasal dari route yang dipilih dan tidak dapat diganti dalam mode normal |
| AC-04 | Durasi panjang | HH:MM:SS mendukung sesi 6 jam lebih dan snapshot rute konsisten |
| AC-05 | Start ganda | Klik ganda/retry menghasilkan satu sesi aktif |
| AC-06 | Visual globe | Tekstur, marker, busur dan pesawat tampil sebagai objek 3D dan koordinat benar |
| AC-07 | Progres pesawat | Posisi 0%, 50%, 100% sesuai awal, tengah dan tujuan rute |
| AC-08 | Kamera/cahaya | Rotate, zoom, reset dan mode cahaya berfungsi tanpa mengubah timer |
| AC-09 | Pause/resume | Diam selama paused tidak menambah waktu. Resume melanjutkan progres yang sama |
| AC-10 | Close/reopen | Tutup tab saat running, buka lagi, pulih paused dan tidak completed otomatis |
| AC-11 | Force kill/offline | Tanpa event penutupan, pemulihan memakai checkpoint terakhir dan membutuhkan resume |
| AC-12 | Dua tab/perangkat | Bootstrap baru menjeda/mengambil alih secara atomik, run lama tidak dapat menambah progres |
| AC-13 | Jam perangkat berubah | Mengubah jam lokal tidak mengubah progres server |
| AC-14 | Retry/konflik | Heartbeat duplikat, sequence lama dan aksi setelah final tidak menambah waktu/statistik |
| AC-15 | Complete/cancel | Selesai memberi ringkasan dan statistik sekali, cancel menyimpan waktu parsial |
| AC-16 | Persistensi | Akun dan riwayat tersedia setelah login ulang dan redeploy dengan database yang sama |
| AC-17 | Mode demo | Durasi 60 detik berfungsi, berlabel, dan dikecualikan dari statistik normal |
| AC-18 | Deployment Vercel | Build production berhasil di Vercel, URL HTTPS dapat diakses, koneksi PostgreSQL/Xata serta migrasi/seed berhasil, akun baru dan sesi dapat dipakai dari browser lain |
| AC-19 | Responsivitas | Form dan kontrol terbaca serta dapat digunakan pada desktop dan ponsel |

Agent menulis pengujian bermakna untuk transisi timer, auto-pause recovery, idempotency, durasi rute, dan otorisasi. Gunakan jam terkontrol untuk menguji sesi berjam-jam. Jalankan smoke test dari UI serta mode demo. Catat hasil aktual dan bagian yang belum teruji.

## 15. Rencana implementasi untuk deadline besok

Urutan berikut menyatakan prioritas hasil, bukan janji estimasi waktu yang sudah diukur.

1. Inisialisasi project, siapkan schema/migration, seed airport/rute, dan autentikasi.
2. Selesaikan state machine sesi serta start, heartbeat, pause, resume, cancel, complete dan pemulihan. Uji sebelum menghubungkan animasi.
3. Hubungkan globe/pesawat/rute dengan satu sumber progres yang sama seperti countdown.
4. Lengkapi pemilihan rute, boarding pass, landing, riwayat dan statistik.
5. Tambahkan kamera, mode pencahayaan, mode demo, dan polishing sesuai Stitch.
6. Jalankan validasi build/typecheck, pengujian penting, deployment, dan smoke test akun baru pada URL akhir.

Agent dapat mengerjakan scene awal bersamaan secara lokal dengan fondasi aplikasi, tetapi setiap fitur harus terhubung ke backend nyata untuk dianggap selesai. Bila terhambat akses Xata, lanjutkan pengembangan menggunakan PostgreSQL lokal dengan schema yang sama, lalu jalankan migrasi pada Xata saat kredensial tersedia.

## 16. Deployment, konfigurasi, dan handoff

- Target deployment final adalah Vercel. Gunakan preset Next.js dan build production dari repository project dengan lockfile yang sama seperti pengujian lokal.
- Agent menyiapkan dan menjalankan deployment bila akses akun/repository tersedia. Jika akses deployment belum tersedia, serahkan build yang sudah lulus pemeriksaan beserta langkah Vercel yang spesifik dan nyatakan akses yang masih dibutuhkan.
- Pengguna menyiapkan PostgreSQL/Xata dan memberi connection string melalui environment server.
- Gunakan DATABASE_URL serta konfigurasi origin/cookie production yang diperlukan. Dokumentasikan dalam .env.example tanpa nilai rahasia.
- Atur environment Production dan Preview secara eksplisit. Preview menggunakan database atau branch pengujian agar pengujian tidak mengubah data production. Sesuaikan origin aplikasi dengan URL deployment yang sedang digunakan.
- Renderer Bumi/pesawat berjalan di browser. State akun, timer, sequence, idempotency, dan pembatasan login disimpan dalam PostgreSQL agar request yang ditangani instance berbeda tetap konsisten.
- Setiap Route Handler menyelesaikan satu request singkat. Countdown, animasi dan interval heartbeat berjalan pada client, kemudian API memvalidasi checkpoint. Pemulihan timeout direkonsiliasi saat request berikutnya.
- Gunakan connection pool pg yang dipakai ulang pada scope module dan kelola koneksi idle mengikuti panduan Vercel Functions, termasuk attachDatabasePool bila sesuai versi runtime. Batasi ukuran pool menurut kapasitas koneksi Xata, gunakan TLS yang sesuai, dan selalu release koneksi setelah transaksi.
- Pilih region fungsi Vercel yang dekat dengan database jika tersedia pada paket yang digunakan.
- Simpan aset tekstur/model sebagai aset statis yang diikutkan pada deployment atau storage ber-URL stabil. Simpan data persisten aplikasi dalam PostgreSQL.
- Jika driver membutuhkan opsi pooled/direct yang berbeda untuk runtime/migration, jelaskan kebutuhan tersebut berdasarkan koneksi Xata yang diberikan.
- Migrasi dan seed dapat dijalankan ulang secara aman. Jangan mereset data akun untuk memperbarui katalog.
- Jalankan migrasi/seed dengan langkah terkontrol sebelum smoke test production. Pengulangan build dan preview deployment harus menjaga data tetap aman.
- Aset bumi dan pesawat disertakan/dihost dengan path stabil, ukuran terkontrol, dan catatan lisensi.
- Deployment ulang menjaga data pada database eksternal yang sama.
- README memuat instalasi, environment, migrasi, seed, menjalankan project, build, deployment, dan skenario demo.
- Handoff meliputi source code, lockfile, migrasi, seed, .env.example, sumber aset, hasil pengujian, dan URL aplikasi bila akses hosting tersedia.
- Selesai berarti registrasi sampai riwayat berjalan pada database persisten, scene 3D bekerja, auto-pause teruji, dan mode demo dapat diperlihatkan.

## 17. Referensi

### Desain

- [Presentasi Flight Timer, screenshot Stitch pada slide 5–7](https://www.canva.com/design/DAHanxaJrQw/eo58wjk6HSPoB1TxrmTRXQ/edit).

### Durasi penerbangan

- [Garuda Indonesia, penerbangan ke Surabaya](https://www.garuda-indonesia.com/flights/id-id/penerbangan-ke-surabaya). Sumber durasi CGK–SUB dan DPS–SUB.
- [Singapore Airlines, Jakarta ke Singapura](https://www.singaporeair.com/my/en/plan-travel/destinations/flights-from-jakarta-to-singapore/). Sumber rentang CGK–SIN.
- [Singapore Airlines, Singapura ke Jepang](https://www.singaporeair.com/sg/en/plan-travel/destinations/flights-from-singapore-to-japan/). Sumber durasi kota Osaka, Nagoya dan Fukuoka. Airport konkret pada seed harus sesuai kota dan layanan yang dipilih.

### Implementasi

- [Next.js Route Handlers](https://nextjs.org/docs/app/getting-started/route-handlers).
- [React Three Fiber, introduction dan kompatibilitas React](https://r3f.docs.pmnd.rs/getting-started/introduction).
- [Drizzle PostgreSQL](https://orm.drizzle.team/docs/get-started-postgresql).
- [Next.js on Vercel](https://vercel.com/docs/frameworks/full-stack/nextjs).
- [Vercel, connection pooling untuk Functions](https://vercel.com/kb/guide/connection-pooling-with-functions).
- [Xata, akses PostgreSQL langsung](https://xata.io/blog/prisma-postgres-xata-integration). Ikuti connection string dan konfigurasi pada dashboard akun pengguna.
- [MDN sendBeacon dan batasan event penutupan](https://developer.mozilla.org/en-US/docs/Web/API/Navigator/sendBeacon).
- [MDN Page Visibility API](https://developer.mozilla.org/en-US/docs/Web/API/Page_Visibility_API).

Tanggal penelusuran 1 Desember 2026. Sumber durasi merupakan referensi katalog, sedangkan nilai durasi per route adalah pilihan implementasi yang dicatat secara eksplisit. Kondisi penerbangan operasional dapat berubah.
