# Lembar 1.0
Target Linux Mint 22.x amd64. Pasang dengan sudo apt install ./lembar_1.0_amd64.deb dari folder unduhan. Jalankan lembar atau pilih Lembar di menu aplikasi. Hapus dengan sudo apt remove lembar.

Ctrl+O membuka HTML, DOCX atau TXT UTF-8. Ctrl+S menyimpan dokumen kerja HTML. Ctrl+Shift+S mengekspor salinan dengan mengetik ekstensi .docx atau .txt. Setelah ekspor, simpan juga sebagai HTML sebelum menutup. Ctrl+P membuka dialog cetak. Pilih Print to File untuk PDF jika tersedia.

Konversi Pandoc terbatas. Gunakan dokumen tepercaya dan simpan berkas asli. Gambar, font, posisi, komentar, revisi, header dan tata halaman dapat hilang. Penyunting memakai bidang gulir berkelanjutan. Tidak mendukung DOC lama.

## Kompilasi
Gunakan Rust 1.85 dan apt install g++ qtbase5-dev dpkg-dev pandoc. Dari direktori word-me jalankan bash build.sh. Paket muncul di direktori induk. main.rs menangani perintah dan data, qt.cpp menghubungkan editor Qt 5 dengan Rust.
Uji konversi dengan rustc --edition=2021 --test main.rs -o check && ./check

[Unduh installer Linux Mint 22.x](https://github.com/Tbktekno/word-me/raw/main/lembar_1.0_amd64.deb)
