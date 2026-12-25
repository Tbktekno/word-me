# Lembar 2.0

Pengolah kata desktop untuk Linux Mint 22.x amd64, dengan antarmuka bahasa Indonesia. Rust menangani dokumen, konversi, perintah, gabungan surat, ejaan dan pembandingan teks. Qt 5 dan C++ menangani antarmuka, editor dan pencetakan.

![Beranda Lembar](preview.png)

## Instalasi

Unduh [paket Debian](lembar_2.0_amd64.deb). Jalankan perintah ini dari folder unduhan. Paket menggantikan Lembar 1.0 jika sudah dipasang.

```bash
sudo apt install ./lembar_2.0_amd64.deb
lembar
```

Hapus dengan `sudo apt remove lembar`. Buka contoh lewat `lembar Banda.html` dari direktori proyek.

## Penggunaan

- **File** menyediakan dokumen kosong, templat laporan, surat resmi, notulen dan riwayat hidup. Dua belas jalur berkas terbaru disimpan secara lokal.
- **Beranda** memuat gaya judul, kuas format, daftar, perataan dan spasi. Gunakan Alt+Q untuk mencari perintah atau teks, Ctrl+H untuk mencari dan mengganti, serta Ctrl+F1 untuk meringkas pita.
- **Sisipkan** memuat tabel, gambar, tautan, tanggal, simbol, header, footer dan nomor halaman. Gunakan Ctrl+Enter untuk berpindah halaman. Tab Gambar menyisipkan sketsa sebagai PNG.
- **Desain** mengubah warna judul. Tata Letak menyediakan A4, F4, Letter dan Legal, orientasi, margin seragam dan jarak paragraf.
- **Referensi** membuat daftar isi statis dari gaya Judul 1 dan Judul 2. Buat ulang jika judul berubah.
- **Surat** mengganti kolom `{{nama}}` dengan nama yang dimasukkan per baris. Simpan templat terlebih dahulu. Hasil menggantikan isi editor dan dapat diurungkan.
- **Tinjau** membandingkan paragraf dengan teks awal sesi atau versi yang ditandai. Perubahan format tidak dibandingkan. Komentar sebaris ikut dicetak. Ejaan memakai kamus Hunspell di /usr/share/hunspell. Kamus bawaan paket berbahasa Inggris. Untuk bahasa lain, pasang pasangan .dic dan .aff yang sesuai.
- **Tampilan** menyediakan penggaris, navigasi judul, zoom, fokus dan pratinjau cetak. Esc keluar dari fokus.

![Sisipkan](insert.png)

## Format dan batasan

Gunakan HTML sebagai dokumen kerja. Ctrl+S menyimpan dan Ctrl+Shift+S membuat salinan. Simpan otomatis bersifat opsional dan menulis HTML setiap 30 detik. Ekspor DOCX, ODT atau TXT melalui Simpan sebagai dengan mengetik ekstensi yang sesuai. Ekspor tidak mengubah dokumen kerja. Ctrl+P untuk cetak dan tombol Ekspor PDF untuk tata letak tetap.

Gunakan berkas tepercaya. Pandoc dapat membaca sumber eksternal saat konversi. Pertahankan berkas asli. Gambar, komentar, gaya, tata letak, header dan footer dapat berubah atau hilang saat konversi. Aplikasi belum menyediakan kolaborasi daring, pelacakan revisi per penulis, makro atau sinkronisasi Microsoft 365. Uji dilakukan pada Debian 13 secara offscreen.

## Kompilasi dan uji

Gunakan Rust 1.85, g++, qtbase5-dev, libqt5svg5, libhunspell-1.7-0, hunspell-en-us, dpkg-dev, pandoc, poppler-utils dan fonts-liberation.

```bash
bash test.sh
bash build.sh
```

Paket dibangun satu direktori di atas proyek. Ikon Lucide 0.468.0 memakai lisensi ISC dan MIT yang disertakan di [copyright](pkg/usr/share/doc/lembar/copyright).
