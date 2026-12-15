#include <iostream>
#include <string>
#include <cmath>
#include <ctime>
#include <cstring>
#include <cstdint>
#include <fstream>

using namespace std;

const int MAX_BUKU = 200;
const int MAX_ANGGOTA = 200;
const int MAX_TRANSAKSI = 500;
const int LAMA_PINJAM_DEFAULT = 7;
const int MAKS_PINJAM_PER_ANGGOTA = 3;
const int64_t DENDA_PER_HARI_DASAR = 2000;
const int64_t DENDA_PER_HARI_LANJUT = 3000;

const string FILE_BUKU = "data_buku.txt";
const string FILE_ANGGOTA = "data_anggota.txt";
const string FILE_TRANSAKSI = "data_transaksi.txt";
const string FILE_LAPORAN = "laporan_perpustakaan.txt";

struct Tanggal {
    int hari;
    int bulan;
    int tahun;
};

struct Buku {
    int id;
    string judul;
    string penulis;
    string kategori;
    char kodeRak[16];
    int tahunTerbit;
    int stokTotal;
    int stokTersedia;
    int kaliDipinjam;
};

struct Anggota {
    int id;
    string nama;
    string nim;
    string telepon;
    int pinjamanAktif;
    int64_t totalDenda;
};

struct Transaksi {
    int idTransaksi;
    int idBuku;
    int idAnggota;
    Tanggal tglPinjam;
    Tanggal tglJatuhTempo;
    Tanggal tglKembali;
    bool sudahKembali;
    int hariTerlambat;
    int64_t denda;
};

Buku daftarBuku[MAX_BUKU];
int jumlahBuku = 0;

Anggota daftarAnggota[MAX_ANGGOTA];
int jumlahAnggota = 0;

Transaksi daftarTransaksi[MAX_TRANSAKSI];
int jumlahTransaksi = 0;

string toLowerStr(const string& teks) {
    string hasil = teks;
    for (size_t i = 0; i < hasil.length(); ++i) {
        if (hasil[i] >= 'A' && hasil[i] <= 'Z') {
            hasil[i] = static_cast<char>(hasil[i] + ('a' - 'A'));
        }
    }
    return hasil;
}

string trimStr(const string& teks) {
    size_t awal = 0;
    while (awal < teks.length() && (teks[awal] == ' ' || teks[awal] == '\t' || teks[awal] == '\r' || teks[awal] == '\n')) {
        awal++;
    }
    if (awal == teks.length()) {
        return "";
    }
    size_t akhir = teks.length() - 1;
    while (akhir > awal && (teks[akhir] == ' ' || teks[akhir] == '\t' || teks[akhir] == '\r' || teks[akhir] == '\n')) {
        akhir--;
    }
    return teks.substr(awal, akhir - awal + 1);
}

string sanitasiInput(const string& teks) {
    string bersih = trimStr(teks);
    for (size_t i = 0; i < bersih.length(); ++i) {
        if (bersih[i] == '|') {
            bersih[i] = '/';
        }
    }
    return bersih;
}

string padKanan(const string& teks, size_t lebar) {
    if (teks.length() >= lebar) {
        if (lebar > 3) {
            return teks.substr(0, lebar - 3) + "...";
        }
        return teks.substr(0, lebar);
    }
    return teks + string(lebar - teks.length(), ' ');
}

string padKiri(const string& teks, size_t lebar) {
    if (teks.length() >= lebar) {
        return teks.substr(0, lebar);
    }
    return string(lebar - teks.length(), ' ') + teks;
}

string formatRupiah(int64_t nominal) {
    bool negatif = (nominal < 0);
    uint64_t nilai = negatif ? static_cast<uint64_t>(-nominal) : static_cast<uint64_t>(nominal);
    string angka = to_string(nilai);
    string hasil = "";
    int hitung = 0;
    for (int i = static_cast<int>(angka.length()) - 1; i >= 0; --i) {
        if (hitung > 0 && hitung % 3 == 0) {
            hasil = "." + hasil;
        }
        hasil = angka[static_cast<size_t>(i)] + hasil;
        hitung++;
    }
    return (negatif ? "-Rp" : "Rp") + hasil;
}

bool parseInt64Safe(const string& str, int64_t* output) {
    string s = trimStr(str);
    if (s.empty()) {
        return false;
    }
    size_t idx = 0;
    bool negatif = false;
    if (s[0] == '-') {
        negatif = true;
        idx = 1;
    } else if (s[0] == '+') {
        idx = 1;
    }
    if (idx >= s.length()) {
        return false;
    }
    int64_t nilai = 0;
    for (; idx < s.length(); ++idx) {
        if (s[idx] < '0' || s[idx] > '9') {
            return false;
        }
        int digit = s[idx] - '0';
        if (nilai > (INT64_MAX - digit) / 10) {
            return false;
        }
        nilai = nilai * 10 + digit;
    }
    *output = negatif ? -nilai : nilai;
    return true;
}

int bacaIntRentang(const string& prompt, int minVal, int maxVal) {
    string input;
    int64_t nilai = 0;
    while (true) {
        cout << prompt;
        if (!getline(cin, input)) {
            return minVal;
        }
        if (parseInt64Safe(input, &nilai) && nilai >= minVal && nilai <= maxVal) {
            return static_cast<int>(nilai);
        }
        cout << "  [!] Input tidak valid. Masukkan angka antara " << minVal << " sampai " << maxVal << ".\n";
    }
}

string bacaStringWajib(const string& prompt) {
    string input;
    do {
        cout << prompt;
        if (!getline(cin, input)) {
            return "";
        }
        input = sanitasiInput(input);
        if (input.empty()) {
            cout << "  [!] Input tidak boleh kosong.\n";
        }
    } while (input.empty());
    return input;
}

void cetakGaris(int panjang, char karakter = '=') {
    for (int i = 0; i < panjang; ++i) {
        cout << karakter;
    }
    cout << "\n";
}

void jedaLayar() {
    cout << "\nTekan ENTER untuk melanjutkan...";
    string dummy;
    getline(cin, dummy);
}

Tanggal dapatkanTanggalHariIni() {
    time_t sekarang = time(nullptr);
    tm* waktuLokal = localtime(&sekarang);
    Tanggal t;
    t.hari = waktuLokal->tm_mday;
    t.bulan = waktuLokal->tm_mon + 1;
    t.tahun = waktuLokal->tm_year + 1900;
    return t;
}

bool adalahTahunKabisat(int tahun) {
    return (tahun % 4 == 0 && tahun % 100 != 0) || (tahun % 400 == 0);
}

int jumlahHariDalamBulan(int bulan, int tahun) {
    switch (bulan) {
        case 1: case 3: case 5: case 7: case 8: case 10: case 12:
            return 31;
        case 4: case 6: case 9: case 11:
            return 30;
        case 2:
            return adalahTahunKabisat(tahun) ? 29 : 28;
        default:
            return 30;
    }
}

bool validasiTanggal(const Tanggal& t) {
    if (t.tahun < 1900 || t.tahun > 2100) return false;
    if (t.bulan < 1 || t.bulan > 12) return false;
    if (t.hari < 1 || t.hari > jumlahHariDalamBulan(t.bulan, t.tahun)) return false;
    return true;
}

Tanggal tambahHari(Tanggal t, int jumlahHari) {
    tm waktu = {};
    waktu.tm_mday = t.hari + jumlahHari;
    waktu.tm_mon = t.bulan - 1;
    waktu.tm_year = t.tahun - 1900;
    waktu.tm_hour = 12;
    mktime(&waktu);
    Tanggal hasil;
    hasil.hari = waktu.tm_mday;
    hasil.bulan = waktu.tm_mon + 1;
    hasil.tahun = waktu.tm_year + 1900;
    return hasil;
}

int selisihHari(const Tanggal& awal, const Tanggal& akhir) {
    tm tmAwal = {};
    tmAwal.tm_mday = awal.hari;
    tmAwal.tm_mon = awal.bulan - 1;
    tmAwal.tm_year = awal.tahun - 1900;
    tmAwal.tm_hour = 12;

    tm tmAkhir = {};
    tmAkhir.tm_mday = akhir.hari;
    tmAkhir.tm_mon = akhir.bulan - 1;
    tmAkhir.tm_year = akhir.tahun - 1900;
    tmAkhir.tm_hour = 12;

    time_t tAwal = mktime(&tmAwal);
    time_t tAkhir = mktime(&tmAkhir);
    double detik = difftime(tAkhir, tAwal);
    return static_cast<int>(round(detik / 86400.0));
}

string formatTanggal(const Tanggal& t) {
    if (t.tahun == 0) return "-";
    string dd = (t.hari < 10 ? "0" : "") + to_string(t.hari);
    string mm = (t.bulan < 10 ? "0" : "") + to_string(t.bulan);
    return dd + "-" + mm + "-" + to_string(t.tahun);
}

bool parseTanggal(const string& str, Tanggal* t) {
    string s = trimStr(str);
    if (s == "-" || s == "0-0-0") {
        t->hari = 0;
        t->bulan = 0;
        t->tahun = 0;
        return true;
    }
    size_t p1 = s.find('-');
    if (p1 == string::npos) return false;
    size_t p2 = s.find('-', p1 + 1);
    if (p2 == string::npos) return false;

    int64_t h = 0, b = 0, th = 0;
    if (!parseInt64Safe(s.substr(0, p1), &h)) return false;
    if (!parseInt64Safe(s.substr(p1 + 1, p2 - p1 - 1), &b)) return false;
    if (!parseInt64Safe(s.substr(p2 + 1), &th)) return false;

    t->hari = static_cast<int>(h);
    t->bulan = static_cast<int>(b);
    t->tahun = static_cast<int>(th);
    return validasiTanggal(*t);
}

int64_t hitungDendaProgresifRekursif(int hariTerlambat) {
    if (hariTerlambat <= 0) {
        return 0;
    }
    int64_t tarifHariIni = (hariTerlambat <= 7) ? DENDA_PER_HARI_DASAR : DENDA_PER_HARI_LANJUT;
    return tarifHariIni + hitungDendaProgresifRekursif(hariTerlambat - 1);
}

int hitungTotalStokRekursif(const Buku* arr, int n) {
    if (n <= 0) {
        return 0;
    }
    return arr[n - 1].stokTersedia + hitungTotalStokRekursif(arr, n - 1);
}

int64_t hitungTotalDendaRekursif(const Transaksi* arr, int n) {
    if (n <= 0) {
        return 0;
    }
    return arr[n - 1].denda + hitungTotalDendaRekursif(arr, n - 1);
}

bool bandingkanBuku(const Buku& a, const Buku& b, int mode) {
    switch (mode) {
        case 1: return a.id <= b.id;
        case 2: return toLowerStr(a.judul) <= toLowerStr(b.judul);
        case 3: return a.tahunTerbit >= b.tahunTerbit;
        case 4: return a.kaliDipinjam >= b.kaliDipinjam;
        default: return a.id <= b.id;
    }
}

void mergeBuku(Buku* arr, int kiri, int tengah, int kanan, int mode) {
    int n1 = tengah - kiri + 1;
    int n2 = kanan - tengah;

    Buku* L = new Buku[n1];
    Buku* R = new Buku[n2];

    for (int i = 0; i < n1; ++i) L[i] = arr[kiri + i];
    for (int j = 0; j < n2; ++j) R[j] = arr[tengah + 1 + j];

    int i = 0, j = 0, k = kiri;
    while (i < n1 && j < n2) {
        if (bandingkanBuku(L[i], R[j], mode)) {
            arr[k++] = L[i++];
        } else {
            arr[k++] = R[j++];
        }
    }
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];

    delete[] L;
    delete[] R;
}

void mergeSortBukuRekursif(Buku* arr, int kiri, int kanan, int mode) {
    if (kiri >= kanan) {
        return;
    }
    int tengah = kiri + (kanan - kiri) / 2;
    mergeSortBukuRekursif(arr, kiri, tengah, mode);
    mergeSortBukuRekursif(arr, tengah + 1, kanan, mode);
    mergeBuku(arr, kiri, tengah, kanan, mode);
}

int binarySearchBukuRekursif(const Buku* arr, int kiri, int kanan, int targetId) {
    if (kiri > kanan) {
        return -1;
    }
    int tengah = kiri + (kanan - kiri) / 2;
    if (arr[tengah].id == targetId) {
        return tengah;
    } else if (arr[tengah].id > targetId) {
        return binarySearchBukuRekursif(arr, kiri, tengah - 1, targetId);
    } else {
        return binarySearchBukuRekursif(arr, tengah + 1, kanan, targetId);
    }
}

Buku* cariBukuById(int id) {

    if (jumlahBuku > 1) {
        mergeSortBukuRekursif(daftarBuku, 0, jumlahBuku - 1, 1);
    }
    int idx = binarySearchBukuRekursif(daftarBuku, 0, jumlahBuku - 1, id);
    if (idx == -1) {
        return nullptr;
    }
    return &daftarBuku[idx];
}

Anggota* cariAnggotaById(int id) {

    for (Anggota* ptr = daftarAnggota; ptr < daftarAnggota + jumlahAnggota; ++ptr) {
        if (ptr->id == id) {
            return ptr;
        }
    }
    return nullptr;
}

Transaksi* cariTransaksiById(int idTransaksi) {
    for (Transaksi* ptr = daftarTransaksi; ptr < daftarTransaksi + jumlahTransaksi; ++ptr) {
        if (ptr->idTransaksi == idTransaksi) {
            return ptr;
        }
    }
    return nullptr;
}

int generateIdBukuBaru() {
    int maxId = 100;
    for (int i = 0; i < jumlahBuku; ++i) {
        if (daftarBuku[i].id > maxId) maxId = daftarBuku[i].id;
    }
    return maxId + 1;
}

int generateIdAnggotaBaru() {
    int maxId = 200;
    for (int i = 0; i < jumlahAnggota; ++i) {
        if (daftarAnggota[i].id > maxId) maxId = daftarAnggota[i].id;
    }
    return maxId + 1;
}

int generateIdTransaksiBaru() {
    int maxId = 1000;
    for (int i = 0; i < jumlahTransaksi; ++i) {
        if (daftarTransaksi[i].idTransaksi > maxId) maxId = daftarTransaksi[i].idTransaksi;
    }
    return maxId + 1;
}

int pecahKolom(const string& baris, char pemisah, string hasil[], int maxKolom) {
    int jumlah = 0;
    size_t awal = 0;
    while (jumlah < maxKolom) {
        size_t pos = baris.find(pemisah, awal);
        if (pos == string::npos) {
            hasil[jumlah++] = baris.substr(awal);
            break;
        }
        hasil[jumlah++] = baris.substr(awal, pos - awal);
        awal = pos + 1;
    }
    return jumlah;
}

void simpanDataBuku() {
    ofstream file(FILE_BUKU);
    if (!file.is_open()) {
        cout << "  [!] Gagal membuka " << FILE_BUKU << " untuk menyimpan.\n";
        return;
    }
    for (int i = 0; i < jumlahBuku; ++i) {
        const Buku* b = &daftarBuku[i];
        file << b->id << "|"
             << b->judul << "|"
             << b->penulis << "|"
             << b->kategori << "|"
             << b->kodeRak << "|"
             << b->tahunTerbit << "|"
             << b->stokTotal << "|"
             << b->stokTersedia << "|"
             << b->kaliDipinjam << "\n";
    }
    file.close();
}

void muatDataBuku() {
    ifstream file(FILE_BUKU);
    if (!file.is_open()) {
        return;
    }
    jumlahBuku = 0;
    string baris;
    while (getline(file, baris) && jumlahBuku < MAX_BUKU) {
        baris = trimStr(baris);
        if (baris.empty()) continue;

        string kolom[9];
        if (pecahKolom(baris, '|', kolom, 9) == 9) {
            int64_t id, tahun, total, tersedia, dipinjam;
            if (parseInt64Safe(kolom[0], &id) &&
                parseInt64Safe(kolom[5], &tahun) &&
                parseInt64Safe(kolom[6], &total) &&
                parseInt64Safe(kolom[7], &tersedia) &&
                parseInt64Safe(kolom[8], &dipinjam)) {
                Buku& b = daftarBuku[jumlahBuku++];
                b.id = static_cast<int>(id);
                b.judul = kolom[1];
                b.penulis = kolom[2];
                b.kategori = kolom[3];
                strncpy(b.kodeRak, kolom[4].c_str(), sizeof(b.kodeRak) - 1);
                b.kodeRak[sizeof(b.kodeRak) - 1] = '\0';
                b.tahunTerbit = static_cast<int>(tahun);
                b.stokTotal = static_cast<int>(total);
                b.stokTersedia = static_cast<int>(tersedia);
                b.kaliDipinjam = static_cast<int>(dipinjam);
            }
        }
    }
    file.close();
}

void simpanDataAnggota() {
    ofstream file(FILE_ANGGOTA);
    if (!file.is_open()) {
        cout << "  [!] Gagal membuka " << FILE_ANGGOTA << " untuk menyimpan.\n";
        return;
    }
    for (int i = 0; i < jumlahAnggota; ++i) {
        const Anggota* a = &daftarAnggota[i];
        file << a->id << "|"
             << a->nama << "|"
             << a->nim << "|"
             << a->telepon << "|"
             << a->pinjamanAktif << "|"
             << a->totalDenda << "\n";
    }
    file.close();
}

void muatDataAnggota() {
    ifstream file(FILE_ANGGOTA);
    if (!file.is_open()) {
        return;
    }
    jumlahAnggota = 0;
    string baris;
    while (getline(file, baris) && jumlahAnggota < MAX_ANGGOTA) {
        baris = trimStr(baris);
        if (baris.empty()) continue;

        string kolom[6];
        if (pecahKolom(baris, '|', kolom, 6) == 6) {
            int64_t id, aktif, denda;
            if (parseInt64Safe(kolom[0], &id) &&
                parseInt64Safe(kolom[4], &aktif) &&
                parseInt64Safe(kolom[5], &denda)) {
                Anggota& a = daftarAnggota[jumlahAnggota++];
                a.id = static_cast<int>(id);
                a.nama = kolom[1];
                a.nim = kolom[2];
                a.telepon = kolom[3];
                a.pinjamanAktif = static_cast<int>(aktif);
                a.totalDenda = denda;
            }
        }
    }
    file.close();
}

void simpanDataTransaksi() {
    ofstream file(FILE_TRANSAKSI);
    if (!file.is_open()) {
        cout << "  [!] Gagal membuka " << FILE_TRANSAKSI << " untuk menyimpan.\n";
        return;
    }
    for (int i = 0; i < jumlahTransaksi; ++i) {
        const Transaksi* tr = &daftarTransaksi[i];
        file << tr->idTransaksi << "|"
             << tr->idBuku << "|"
             << tr->idAnggota << "|"
             << formatTanggal(tr->tglPinjam) << "|"
             << formatTanggal(tr->tglJatuhTempo) << "|"
             << formatTanggal(tr->tglKembali) << "|"
             << (tr->sudahKembali ? 1 : 0) << "|"
             << tr->hariTerlambat << "|"
             << tr->denda << "\n";
    }
    file.close();
}

void muatDataTransaksi() {
    ifstream file(FILE_TRANSAKSI);
    if (!file.is_open()) {
        return;
    }
    jumlahTransaksi = 0;
    string baris;
    while (getline(file, baris) && jumlahTransaksi < MAX_TRANSAKSI) {
        baris = trimStr(baris);
        if (baris.empty()) continue;

        string kolom[9];
        if (pecahKolom(baris, '|', kolom, 9) == 9) {
            int64_t idTr, idB, idA, kembaliFlag, telat, denda;
            Tanggal tp, tjt, tk;
            if (parseInt64Safe(kolom[0], &idTr) &&
                parseInt64Safe(kolom[1], &idB) &&
                parseInt64Safe(kolom[2], &idA) &&
                parseTanggal(kolom[3], &tp) &&
                parseTanggal(kolom[4], &tjt) &&
                parseTanggal(kolom[5], &tk) &&
                parseInt64Safe(kolom[6], &kembaliFlag) &&
                parseInt64Safe(kolom[7], &telat) &&
                parseInt64Safe(kolom[8], &denda)) {
                Transaksi& tr = daftarTransaksi[jumlahTransaksi++];
                tr.idTransaksi = static_cast<int>(idTr);
                tr.idBuku = static_cast<int>(idB);
                tr.idAnggota = static_cast<int>(idA);
                tr.tglPinjam = tp;
                tr.tglJatuhTempo = tjt;
                tr.tglKembali = tk;
                tr.sudahKembali = (kembaliFlag == 1);
                tr.hariTerlambat = static_cast<int>(telat);
                tr.denda = denda;
            }
        }
    }
    file.close();
}

void simpanSemuaData() {
    simpanDataBuku();
    simpanDataAnggota();
    simpanDataTransaksi();
}

void muatSemuaData() {
    muatDataBuku();
    muatDataAnggota();
    muatDataTransaksi();
}

void tampilkanTabelBuku(const Buku* arr, int n) {
    if (n == 0) {
        cout << "\n  Belum ada data buku di perpustakaan.\n";
        return;
    }
    cout << "\n";
    cetakGaris(102, '=');
    cout << "| " << padKanan("ID", 5)
         << "| " << padKanan("Judul Buku", 28)
         << "| " << padKanan("Penulis", 18)
         << "| " << padKanan("Kategori", 13)
         << "| " << padKanan("Rak", 6)
         << "| " << padKiri("Thn", 4)
         << " | " << padKiri("Stok", 7)
         << " | " << padKiri("Pinjam", 6) << " |\n";
    cetakGaris(102, '-');

    for (const Buku* ptr = arr; ptr < arr + n; ++ptr) {
        string infoStok = to_string(ptr->stokTersedia) + "/" + to_string(ptr->stokTotal);
        cout << "| " << padKanan(to_string(ptr->id), 5)
             << "| " << padKanan(ptr->judul, 28)
             << "| " << padKanan(ptr->penulis, 18)
             << "| " << padKanan(ptr->kategori, 13)
             << "| " << padKanan(string(ptr->kodeRak), 6)
             << "| " << padKiri(to_string(ptr->tahunTerbit), 4)
             << " | " << padKiri(infoStok, 7)
             << " | " << padKiri(to_string(ptr->kaliDipinjam), 6) << " |\n";
    }
    cetakGaris(102, '=');
    cout << "Total Judul: " << n << " | Total Eksemplar Tersedia (Rekursif): "
         << hitungTotalStokRekursif(arr, n) << "\n";
}

void tampilkanDetailBuku(const Buku* b) {
    if (b == nullptr) return;
    cout << "\n";
    cetakGaris(52, '-');
    cout << "  DETAIL BUKU [ID: " << b->id << "]\n";
    cetakGaris(52, '-');
    cout << "  Judul         : " << b->judul << "\n";
    cout << "  Penulis       : " << b->penulis << "\n";
    cout << "  Kategori      : " << b->kategori << "\n";
    cout << "  Kode Rak      : " << b->kodeRak << "\n";
    cout << "  Tahun Terbit  : " << b->tahunTerbit << "\n";
    cout << "  Stok Tersedia : " << b->stokTersedia << " dari " << b->stokTotal << " eksemplar\n";
    cout << "  Total Dipinjam: " << b->kaliDipinjam << " kali\n";
    cetakGaris(52, '-');
}

void tambahBuku() {
    if (jumlahBuku >= MAX_BUKU) {
        cout << "\n  [!] Kapasitas katalog buku penuh (" << MAX_BUKU << " judul).\n";
        return;
    }
    cout << "\n--- TAMBAH BUKU BARU ---\n";
    Buku* b = &daftarBuku[jumlahBuku];
    b->id = generateIdBukuBaru();
    b->judul = bacaStringWajib("  Judul Buku     : ");
    b->penulis = bacaStringWajib("  Penulis        : ");
    b->kategori = bacaStringWajib("  Kategori       : ");

    string rak = bacaStringWajib("  Kode Rak (cth: R-A1): ");
    strncpy(b->kodeRak, rak.c_str(), sizeof(b->kodeRak) - 1);
    b->kodeRak[sizeof(b->kodeRak) - 1] = '\0';

    b->tahunTerbit = bacaIntRentang("  Tahun Terbit   : ", 1900, 2030);
    b->stokTotal = bacaIntRentang("  Jumlah Stok    : ", 1, 500);
    b->stokTersedia = b->stokTotal;
    b->kaliDipinjam = 0;

    jumlahBuku++;
    simpanDataBuku();
    cout << "\n  [OK] Buku berhasil ditambahkan dengan ID: " << b->id << "\n";
}

void ubahBuku() {
    if (jumlahBuku == 0) {
        cout << "\n  [!] Data buku masih kosong.\n";
        return;
    }
    tampilkanTabelBuku(daftarBuku, jumlahBuku);
    int id = bacaIntRentang("\nMasukkan ID Buku yang ingin diubah: ", 1, 999999);
    Buku* b = cariBukuById(id);
    if (b == nullptr) {
        cout << "  [!] Buku dengan ID " << id << " tidak ditemukan.\n";
        return;
    }
    tampilkanDetailBuku(b);
    cout << "  (Kosongkan & tekan ENTER jika tidak ingin mengubah field teks)\n";

    cout << "  Judul baru [" << b->judul << "]: ";
    string input;
    getline(cin, input);
    input = sanitasiInput(input);
    if (!input.empty()) b->judul = input;

    cout << "  Penulis baru [" << b->penulis << "]: ";
    getline(cin, input);
    input = sanitasiInput(input);
    if (!input.empty()) b->penulis = input;

    cout << "  Kategori baru [" << b->kategori << "]: ";
    getline(cin, input);
    input = sanitasiInput(input);
    if (!input.empty()) b->kategori = input;

    cout << "  Kode Rak baru [" << b->kodeRak << "]: ";
    getline(cin, input);
    input = sanitasiInput(input);
    if (!input.empty()) {
        strncpy(b->kodeRak, input.c_str(), sizeof(b->kodeRak) - 1);
        b->kodeRak[sizeof(b->kodeRak) - 1] = '\0';
    }

    int sedangDipinjam = b->stokTotal - b->stokTersedia;
    int stokBaru = bacaIntRentang("  Stok Total baru (min " + to_string(sedangDipinjam) + "): ", sedangDipinjam, 500);
    b->stokTotal = stokBaru;
    b->stokTersedia = stokBaru - sedangDipinjam;

    simpanDataBuku();
    cout << "\n  [OK] Data buku ID " << b->id << " berhasil diperbarui.\n";
}

void hapusBuku() {
    if (jumlahBuku == 0) {
        cout << "\n  [!] Data buku masih kosong.\n";
        return;
    }
    tampilkanTabelBuku(daftarBuku, jumlahBuku);
    int id = bacaIntRentang("\nMasukkan ID Buku yang ingin dihapus: ", 1, 999999);
    Buku* b = cariBukuById(id);
    if (b == nullptr) {
        cout << "  [!] Buku dengan ID " << id << " tidak ditemukan.\n";
        return;
    }
    if (b->stokTersedia < b->stokTotal) {
        cout << "  [!] Buku tidak dapat dihapus karena masih ada eksemplar yang sedang dipinjam.\n";
        return;
    }

    int idx = static_cast<int>(b - daftarBuku);
    for (int i = idx; i < jumlahBuku - 1; ++i) {
        daftarBuku[i] = daftarBuku[i + 1];
    }
    jumlahBuku--;
    simpanDataBuku();
    cout << "  [OK] Buku ID " << id << " berhasil dihapus.\n";
}

void cariBukuMenu() {
    if (jumlahBuku == 0) {
        cout << "\n  [!] Data buku masih kosong.\n";
        return;
    }
    cout << "\n--- PENCARIAN BUKU ---\n";
    cout << "  1. Cari berdasarkan ID (Binary Search Rekursif)\n";
    cout << "  2. Cari berdasarkan Kata Kunci Judul/Penulis/Kategori\n";
    cout << "  3. Cari berdasarkan Kode Rak (Exact Match <cstring>)\n";
    int pilih = bacaIntRentang("  Pilih metode [1-3]: ", 1, 3);

    if (pilih == 1) {
        int id = bacaIntRentang("  Masukkan ID Buku: ", 1, 999999);
        Buku* b = cariBukuById(id);
        if (b != nullptr) {
            tampilkanDetailBuku(b);
        } else {
            cout << "  [!] Buku dengan ID " << id << " tidak ditemukan.\n";
        }
    } else if (pilih == 2) {
        string kata = toLowerStr(bacaStringWajib("  Masukkan kata kunci: "));
        Buku hasil[MAX_BUKU];
        int jumlahHasil = 0;
        for (int i = 0; i < jumlahBuku; ++i) {
            if (toLowerStr(daftarBuku[i].judul).find(kata) != string::npos ||
                toLowerStr(daftarBuku[i].penulis).find(kata) != string::npos ||
                toLowerStr(daftarBuku[i].kategori).find(kata) != string::npos) {
                hasil[jumlahHasil++] = daftarBuku[i];
            }
        }
        if (jumlahHasil == 0) {
            cout << "  [!] Tidak ada buku yang cocok dengan kata kunci tersebut.\n";
        } else {
            tampilkanTabelBuku(hasil, jumlahHasil);
        }
    } else {
        string rak = bacaStringWajib("  Masukkan Kode Rak (persis, cth: R-A1): ");
        Buku hasil[MAX_BUKU];
        int jumlahHasil = 0;
        for (int i = 0; i < jumlahBuku; ++i) {
            if (strcmp(daftarBuku[i].kodeRak, rak.c_str()) == 0) {
                hasil[jumlahHasil++] = daftarBuku[i];
            }
        }
        if (jumlahHasil == 0) {
            cout << "  [!] Tidak ada buku di rak " << rak << ".\n";
        } else {
            tampilkanTabelBuku(hasil, jumlahHasil);
        }
    }
}

void urutkanBukuMenu() {
    if (jumlahBuku == 0) {
        cout << "\n  [!] Data buku masih kosong.\n";
        return;
    }
    cout << "\n--- URUTKAN KATALOG BUKU (MERGE SORT REKURSIF) ---\n";
    cout << "  1. Berdasarkan ID (Terkecil - Terbesar)\n";
    cout << "  2. Berdasarkan Judul (A - Z)\n";
    cout << "  3. Berdasarkan Tahun Terbit (Terbaru - Terlama)\n";
    cout << "  4. Berdasarkan Popularitas (Paling Sering Dipinjam)\n";
    int mode = bacaIntRentang("  Pilih mode pengurutan [1-4]: ", 1, 4);

    mergeSortBukuRekursif(daftarBuku, 0, jumlahBuku - 1, mode);
    tampilkanTabelBuku(daftarBuku, jumlahBuku);
}

void menuBuku() {
    int pilihan = 0;
    do {
        cout << "\n";
        cetakGaris(50, '=');
        cout << "  MENU MANAJEMEN BUKU\n";
        cetakGaris(50, '=');
        cout << "  1. Tampilkan Semua Buku\n";
        cout << "  2. Tambah Buku Baru\n";
        cout << "  3. Ubah Data Buku\n";
        cout << "  4. Hapus Buku\n";
        cout << "  5. Cari Buku (Binary Search Rekursif / Keyword)\n";
        cout << "  6. Urutkan Buku (Merge Sort Rekursif)\n";
        cout << "  0. Kembali ke Menu Utama\n";
        cetakGaris(50, '-');
        pilihan = bacaIntRentang("  Pilihan [0-6]: ", 0, 6);

        switch (pilihan) {
            case 1: tampilkanTabelBuku(daftarBuku, jumlahBuku); jedaLayar(); break;
            case 2: tambahBuku(); jedaLayar(); break;
            case 3: ubahBuku(); jedaLayar(); break;
            case 4: hapusBuku(); jedaLayar(); break;
            case 5: cariBukuMenu(); jedaLayar(); break;
            case 6: urutkanBukuMenu(); jedaLayar(); break;
            case 0: break;
        }
    } while (pilihan != 0);
}

void tampilkanTabelAnggota() {
    if (jumlahAnggota == 0) {
        cout << "\n  Belum ada anggota terdaftar.\n";
        return;
    }
    cout << "\n";
    cetakGaris(88, '=');
    cout << "| " << padKanan("ID", 5)
         << "| " << padKanan("Nama Anggota", 24)
         << "| " << padKanan("NIM", 14)
         << "| " << padKanan("Telepon", 15)
         << "| " << padKiri("Aktif", 5)
         << " | " << padKiri("Total Denda", 12) << " |\n";
    cetakGaris(88, '-');

    for (const Anggota* ptr = daftarAnggota; ptr < daftarAnggota + jumlahAnggota; ++ptr) {
        cout << "| " << padKanan(to_string(ptr->id), 5)
             << "| " << padKanan(ptr->nama, 24)
             << "| " << padKanan(ptr->nim, 14)
             << "| " << padKanan(ptr->telepon, 15)
             << "| " << padKiri(to_string(ptr->pinjamanAktif), 5)
             << " | " << padKiri(formatRupiah(ptr->totalDenda), 12) << " |\n";
    }
    cetakGaris(88, '=');
    cout << "Total Anggota Terdaftar: " << jumlahAnggota << "\n";
}

void tambahAnggota() {
    if (jumlahAnggota >= MAX_ANGGOTA) {
        cout << "\n  [!] Kapasitas anggota penuh (" << MAX_ANGGOTA << ").\n";
        return;
    }
    cout << "\n--- PENDAFTARAN ANGGOTA BARU ---\n";
    string nama = bacaStringWajib("  Nama Lengkap : ");
    string nim = bacaStringWajib("  NIM          : ");

    for (int i = 0; i < jumlahAnggota; ++i) {
        if (toLowerStr(daftarAnggota[i].nim) == toLowerStr(nim)) {
            cout << "  [!] Anggota dengan NIM " << nim << " sudah terdaftar!\n";
            return;
        }
    }
    string telp = bacaStringWajib("  No. Telepon  : ");

    Anggota* a = &daftarAnggota[jumlahAnggota++];
    a->id = generateIdAnggotaBaru();
    a->nama = nama;
    a->nim = nim;
    a->telepon = telp;
    a->pinjamanAktif = 0;
    a->totalDenda = 0;

    simpanDataAnggota();
    cout << "\n  [OK] Anggota berhasil didaftarkan dengan ID: " << a->id << "\n";
}

void cariAnggota() {
    if (jumlahAnggota == 0) {
        cout << "\n  [!] Data anggota masih kosong.\n";
        return;
    }
    string kata = toLowerStr(bacaStringWajib("\n  Masukkan Nama atau NIM yang dicari: "));
    bool ketemu = false;
    cout << "\n";
    for (int i = 0; i < jumlahAnggota; ++i) {
        if (toLowerStr(daftarAnggota[i].nama).find(kata) != string::npos ||
            toLowerStr(daftarAnggota[i].nim).find(kata) != string::npos) {
            const Anggota* a = &daftarAnggota[i];
            cout << "  [" << a->id << "] " << a->nama << " | NIM: " << a->nim
                 << " | Telp: " << a->telepon
                 << " | Pinjaman Aktif: " << a->pinjamanAktif
                 << " | Denda: " << formatRupiah(a->totalDenda) << "\n";
            ketemu = true;
        }
    }
    if (!ketemu) {
        cout << "  [!] Anggota tidak ditemukan.\n";
    }
}

void ubahAnggota() {
    if (jumlahAnggota == 0) {
        cout << "\n  [!] Data anggota masih kosong.\n";
        return;
    }
    tampilkanTabelAnggota();
    int id = bacaIntRentang("\nMasukkan ID Anggota yang ingin diubah: ", 1, 999999);
    Anggota* a = cariAnggotaById(id);
    if (a == nullptr) {
        cout << "  [!] Anggota dengan ID " << id << " tidak ditemukan.\n";
        return;
    }

    cout << "\n--- UBAH DATA ANGGOTA [ID: " << a->id << "] ---\n";
    cout << "  (Kosongkan & tekan ENTER jika tidak ingin mengubah field)\n";

    string input;
    cout << "  Nama baru [" << a->nama << "]: ";
    getline(cin, input);
    input = sanitasiInput(input);
    if (!input.empty()) a->nama = input;

    cout << "  NIM baru [" << a->nim << "]: ";
    getline(cin, input);
    input = sanitasiInput(input);
    if (!input.empty()) {
        bool duplikat = false;
        for (int i = 0; i < jumlahAnggota; ++i) {
            if (daftarAnggota[i].id != a->id &&
                toLowerStr(daftarAnggota[i].nim) == toLowerStr(input)) {
                duplikat = true;
                break;
            }
        }
        if (duplikat) {
            cout << "  [!] NIM " << input << " sudah digunakan anggota lain. NIM tidak diubah.\n";
        } else {
            a->nim = input;
        }
    }

    cout << "  No. Telepon baru [" << a->telepon << "]: ";
    getline(cin, input);
    input = sanitasiInput(input);
    if (!input.empty()) a->telepon = input;

    simpanDataAnggota();
    cout << "\n  [OK] Data anggota ID " << a->id << " berhasil diperbarui.\n";
}

void hapusAnggota() {
    if (jumlahAnggota == 0) {
        cout << "\n  [!] Data anggota masih kosong.\n";
        return;
    }
    tampilkanTabelAnggota();
    int id = bacaIntRentang("\nMasukkan ID Anggota yang ingin dihapus: ", 1, 999999);
    Anggota* a = cariAnggotaById(id);
    if (a == nullptr) {
        cout << "  [!] Anggota dengan ID " << id << " tidak ditemukan.\n";
        return;
    }
    if (a->pinjamanAktif > 0) {
        cout << "  [!] Anggota tidak dapat dihapus karena masih memiliki "
             << a->pinjamanAktif << " buku yang sedang dipinjam.\n";
        return;
    }

    int idx = static_cast<int>(a - daftarAnggota);
    for (int i = idx; i < jumlahAnggota - 1; ++i) {
        daftarAnggota[i] = daftarAnggota[i + 1];
    }
    jumlahAnggota--;
    simpanDataAnggota();
    cout << "  [OK] Anggota ID " << id << " berhasil dihapus.\n";
}

void menuAnggota() {
    int pilihan = 0;
    do {
        cout << "\n";
        cetakGaris(50, '=');
        cout << "  MENU MANAJEMEN ANGGOTA\n";
        cetakGaris(50, '=');
        cout << "  1. Tampilkan Daftar Anggota\n";
        cout << "  2. Daftarkan Anggota Baru\n";
        cout << "  3. Ubah Data Anggota\n";
        cout << "  4. Hapus Anggota\n";
        cout << "  5. Cari Anggota (Nama / NIM)\n";
        cout << "  0. Kembali ke Menu Utama\n";
        cetakGaris(50, '-');
        pilihan = bacaIntRentang("  Pilihan [0-5]: ", 0, 5);

        switch (pilihan) {
            case 1: tampilkanTabelAnggota(); jedaLayar(); break;
            case 2: tambahAnggota(); jedaLayar(); break;
            case 3: ubahAnggota(); jedaLayar(); break;
            case 4: hapusAnggota(); jedaLayar(); break;
            case 5: cariAnggota(); jedaLayar(); break;
            case 0: break;
        }
    } while (pilihan != 0);
}

void tampilkanTabelTransaksi(bool hanyaAktif) {
    int tampil = 0;
    cout << "\n";
    cetakGaris(108, '=');
    cout << "| " << padKanan("ID Tr", 6)
         << "| " << padKanan("Buku (ID)", 24)
         << "| " << padKanan("Anggota (ID)", 20)
         << "| " << padKanan("Tgl Pinjam", 11)
         << "| " << padKanan("Jatuh Tempo", 12)
         << "| " << padKanan("Status", 10)
         << "| " << padKiri("Denda", 11) << " |\n";
    cetakGaris(108, '-');

    for (int i = 0; i < jumlahTransaksi; ++i) {
        const Transaksi* tr = &daftarTransaksi[i];
        if (hanyaAktif && tr->sudahKembali) continue;

        Buku* b = cariBukuById(tr->idBuku);
        Anggota* a = cariAnggotaById(tr->idAnggota);
        string namaBuku = (b != nullptr) ? (b->judul + " (" + to_string(b->id) + ")") : ("ID " + to_string(tr->idBuku));
        string namaAnggota = (a != nullptr) ? (a->nama + " (" + to_string(a->id) + ")") : ("ID " + to_string(tr->idAnggota));
        string status = tr->sudahKembali ? "Kembali" : "Dipinjam";

        cout << "| " << padKanan(to_string(tr->idTransaksi), 6)
             << "| " << padKanan(namaBuku, 24)
             << "| " << padKanan(namaAnggota, 20)
             << "| " << padKanan(formatTanggal(tr->tglPinjam), 11)
             << "| " << padKanan(formatTanggal(tr->tglJatuhTempo), 12)
             << "| " << padKanan(status, 10)
             << "| " << padKiri(formatRupiah(tr->denda), 11) << " |\n";
        tampil++;
    }
    cetakGaris(108, '=');
    if (tampil == 0) {
        cout << (hanyaAktif ? "  Tidak ada peminjaman aktif saat ini.\n" : "  Belum ada riwayat transaksi.\n");
    } else {
        cout << "Total ditampilkan: " << tampil << " transaksi.\n";
    }
}

void prosesPeminjaman() {
    if (jumlahBuku == 0 || jumlahAnggota == 0) {
        cout << "\n  [!] Pastikan data buku dan anggota sudah tersedia terlebih dahulu.\n";
        return;
    }
    if (jumlahTransaksi >= MAX_TRANSAKSI) {
        cout << "\n  [!] Kapasitas riwayat transaksi penuh.\n";
        return;
    }

    tampilkanTabelAnggota();
    int idAnggota = bacaIntRentang("\n  Masukkan ID Anggota peminjam: ", 1, 999999);
    Anggota* anggota = cariAnggotaById(idAnggota);
    if (anggota == nullptr) {
        cout << "  [!] Anggota tidak ditemukan.\n";
        return;
    }
    if (anggota->pinjamanAktif >= MAKS_PINJAM_PER_ANGGOTA) {
        cout << "  [!] Anggota sudah mencapai batas maksimal peminjaman ("
             << MAKS_PINJAM_PER_ANGGOTA << " buku aktif).\n";
        return;
    }

    tampilkanTabelBuku(daftarBuku, jumlahBuku);
    int idBuku = bacaIntRentang("\n  Masukkan ID Buku yang dipinjam: ", 1, 999999);
    Buku* buku = cariBukuById(idBuku);
    if (buku == nullptr) {
        cout << "  [!] Buku tidak ditemukan.\n";
        return;
    }
    if (buku->stokTersedia <= 0) {
        cout << "  [!] Stok buku \"" << buku->judul << "\" sedang habis.\n";
        return;
    }

    int durasi = bacaIntRentang("  Lama peminjaman dalam hari [1-14, default 7]: ", 1, 14);
    Tanggal hariIni = dapatkanTanggalHariIni();
    Tanggal jatuhTempo = tambahHari(hariIni, durasi);

    Transaksi* tr = &daftarTransaksi[jumlahTransaksi++];
    tr->idTransaksi = generateIdTransaksiBaru();
    tr->idBuku = buku->id;
    tr->idAnggota = anggota->id;
    tr->tglPinjam = hariIni;
    tr->tglJatuhTempo = jatuhTempo;
    tr->tglKembali = {0, 0, 0};
    tr->sudahKembali = false;
    tr->hariTerlambat = 0;
    tr->denda = 0;

    buku->stokTersedia--;
    buku->kaliDipinjam++;
    anggota->pinjamanAktif++;

    simpanSemuaData();

    cout << "\n";
    cetakGaris(52, '*');
    cout << "  STRUK PEMINJAMAN BERHASIL\n";
    cetakGaris(52, '-');
    cout << "  ID Transaksi   : " << tr->idTransaksi << "\n";
    cout << "  Peminjam       : " << anggota->nama << " (" << anggota->nim << ")\n";
    cout << "  Buku           : " << buku->judul << "\n";
    cout << "  Tanggal Pinjam : " << formatTanggal(tr->tglPinjam) << "\n";
    cout << "  Jatuh Tempo    : " << formatTanggal(tr->tglJatuhTempo) << "\n";
    cout << "  Info Denda     : Rp2.000/hari (hari 1-7), Rp3.000/hari (>7 hari)\n";
    cetakGaris(52, '*');
}

void prosesPengembalian() {
    tampilkanTabelTransaksi(true);
    int idTr = bacaIntRentang("\n  Masukkan ID Transaksi yang dikembalikan (0 untuk batal): ", 0, 999999);
    if (idTr == 0) return;

    Transaksi* tr = cariTransaksiById(idTr);
    if (tr == nullptr) {
        cout << "  [!] Transaksi tidak ditemukan.\n";
        return;
    }
    if (tr->sudahKembali) {
        cout << "  [!] Transaksi ini sudah dikembalikan sebelumnya.\n";
        return;
    }

    Tanggal tglKembali = dapatkanTanggalHariIni();
    cout << "  Tanggal hari ini: " << formatTanggal(tglKembali) << "\n";
    cout << "  Gunakan tanggal hari ini? (1 = Ya, 2 = Input tanggal manual untuk simulasi): ";
    int opsiTgl = bacaIntRentang("", 1, 2);
    if (opsiTgl == 2) {
        Tanggal manual;
        while (true) {
            string s = bacaStringWajib("  Masukkan tanggal pengembalian (DD-MM-YYYY): ");
            if (parseTanggal(s, &manual) && manual.tahun != 0) {
                if (selisihHari(tr->tglPinjam, manual) >= 0) {
                    tglKembali = manual;
                    break;
                }
                cout << "  [!] Tanggal kembali tidak boleh sebelum tanggal pinjam ("
                     << formatTanggal(tr->tglPinjam) << ").\n";
            } else {
                cout << "  [!] Format tanggal salah. Contoh: 25-12-2026\n";
            }
        }
    }

    int telat = selisihHari(tr->tglJatuhTempo, tglKembali);
    if (telat < 0) telat = 0;

    int64_t totalDenda = hitungDendaProgresifRekursif(telat);

    tr->tglKembali = tglKembali;
    tr->sudahKembali = true;
    tr->hariTerlambat = telat;
    tr->denda = totalDenda;

    Buku* buku = cariBukuById(tr->idBuku);
    if (buku != nullptr) {
        buku->stokTersedia++;
    }
    Anggota* anggota = cariAnggotaById(tr->idAnggota);
    if (anggota != nullptr) {
        if (anggota->pinjamanAktif > 0) anggota->pinjamanAktif--;
        anggota->totalDenda += totalDenda;
    }

    simpanSemuaData();

    cout << "\n";
    cetakGaris(52, '*');
    cout << "  STRUK PENGEMBALIAN BUKU\n";
    cetakGaris(52, '-');
    cout << "  ID Transaksi    : " << tr->idTransaksi << "\n";
    cout << "  Jatuh Tempo     : " << formatTanggal(tr->tglJatuhTempo) << "\n";
    cout << "  Tgl Kembali     : " << formatTanggal(tr->tglKembali) << "\n";
    cout << "  Keterlambatan   : " << tr->hariTerlambat << " hari\n";
    cout << "  Denda (Rekursif): " << formatRupiah(tr->denda) << "\n";
    cetakGaris(52, '*');
}

void ubahTransaksi() {
    if (jumlahTransaksi == 0) {
        cout << "\n  [!] Belum ada data transaksi.\n";
        return;
    }
    tampilkanTabelTransaksi(false);
    int idTr = bacaIntRentang("\n  Masukkan ID Transaksi yang ingin diubah (0 untuk batal): ", 0, 999999);
    if (idTr == 0) return;

    Transaksi* tr = cariTransaksiById(idTr);
    if (tr == nullptr) {
        cout << "  [!] Transaksi dengan ID " << idTr << " tidak ditemukan.\n";
        return;
    }

    cout << "\n--- UBAH DATA TRANSAKSI [ID: " << tr->idTransaksi << "] ---\n";
    cout << "  Status saat ini : " << (tr->sudahKembali ? "Kembali" : "Dipinjam") << "\n";
    cout << "  Tgl Pinjam      : " << formatTanggal(tr->tglPinjam) << "\n";
    cout << "  Jatuh Tempo     : " << formatTanggal(tr->tglJatuhTempo) << "\n";
    if (tr->sudahKembali) {
        cout << "  Tgl Kembali     : " << formatTanggal(tr->tglKembali) << "\n";
        cout << "  Denda saat ini  : " << formatRupiah(tr->denda) << "\n";
    }
    cout << "  (Kosongkan & tekan ENTER jika tidak ingin mengubah tanggal)\n";

    string input;
    while (true) {
        cout << "  Jatuh Tempo baru (DD-MM-YYYY) [" << formatTanggal(tr->tglJatuhTempo) << "]: ";
        getline(cin, input);
        input = trimStr(input);
        if (input.empty()) break;
        Tanggal tBaru;
        if (parseTanggal(input, &tBaru) && tBaru.tahun != 0) {
            if (selisihHari(tr->tglPinjam, tBaru) >= 0) {
                tr->tglJatuhTempo = tBaru;
                break;
            }
            cout << "  [!] Jatuh tempo tidak boleh sebelum tanggal pinjam.\n";
        } else {
            cout << "  [!] Format tanggal tidak valid. Contoh: 25-12-2026\n";
        }
    }

    if (tr->sudahKembali) {
        while (true) {
            cout << "  Tgl Kembali baru (DD-MM-YYYY) [" << formatTanggal(tr->tglKembali) << "]: ";
            getline(cin, input);
            input = trimStr(input);
            if (input.empty()) break;
            Tanggal tBaru;
            if (parseTanggal(input, &tBaru) && tBaru.tahun != 0) {
                if (selisihHari(tr->tglPinjam, tBaru) >= 0) {
                    tr->tglKembali = tBaru;
                    break;
                }
                cout << "  [!] Tanggal kembali tidak boleh sebelum tanggal pinjam.\n";
            } else {
                cout << "  [!] Format tanggal tidak valid. Contoh: 25-12-2026\n";
            }
        }

        int64_t dendaLama = tr->denda;
        int telatBaru = selisihHari(tr->tglJatuhTempo, tr->tglKembali);
        if (telatBaru < 0) telatBaru = 0;
        int64_t dendaBaru = hitungDendaProgresifRekursif(telatBaru);

        tr->hariTerlambat = telatBaru;
        tr->denda = dendaBaru;

        Anggota* anggota = cariAnggotaById(tr->idAnggota);
        if (anggota != nullptr) {
            anggota->totalDenda = anggota->totalDenda - dendaLama + dendaBaru;
            if (anggota->totalDenda < 0) anggota->totalDenda = 0;
        }
    }

    simpanSemuaData();
    cout << "\n  [OK] Data transaksi ID " << tr->idTransaksi << " berhasil diperbarui.\n";
}

void hapusTransaksi() {
    if (jumlahTransaksi == 0) {
        cout << "\n  [!] Belum ada data transaksi.\n";
        return;
    }
    tampilkanTabelTransaksi(false);
    int idTr = bacaIntRentang("\n  Masukkan ID Transaksi yang ingin dihapus (0 untuk batal): ", 0, 999999);
    if (idTr == 0) return;

    Transaksi* tr = cariTransaksiById(idTr);
    if (tr == nullptr) {
        cout << "  [!] Transaksi dengan ID " << idTr << " tidak ditemukan.\n";
        return;
    }

    Buku* buku = cariBukuById(tr->idBuku);
    Anggota* anggota = cariAnggotaById(tr->idAnggota);
    if (!tr->sudahKembali) {
        if (buku != nullptr && buku->stokTersedia < buku->stokTotal) {
            buku->stokTersedia++;
        }
        if (anggota != nullptr && anggota->pinjamanAktif > 0) {
            anggota->pinjamanAktif--;
        }
    } else if (tr->denda > 0 && anggota != nullptr) {
        anggota->totalDenda -= tr->denda;
        if (anggota->totalDenda < 0) anggota->totalDenda = 0;
    }

    int idx = static_cast<int>(tr - daftarTransaksi);
    for (int i = idx; i < jumlahTransaksi - 1; ++i) {
        daftarTransaksi[i] = daftarTransaksi[i + 1];
    }
    jumlahTransaksi--;

    simpanSemuaData();
    cout << "  [OK] Transaksi ID " << idTr << " berhasil dihapus & stok/anggota disinkronkan.\n";
}

void menuTransaksi() {
    int pilihan = 0;
    do {
        cout << "\n";
        cetakGaris(50, '=');
        cout << "  MENU PEMINJAMAN & PENGEMBALIAN\n";
        cetakGaris(50, '=');
        cout << "  1. Pinjam Buku (Tambah Transaksi)\n";
        cout << "  2. Kembalikan Buku (Hitung Denda Otomatis)\n";
        cout << "  3. Lihat Peminjaman Aktif\n";
        cout << "  4. Lihat Semua Riwayat Transaksi\n";
        cout << "  5. Ubah Data Transaksi\n";
        cout << "  6. Hapus Data Transaksi\n";
        cout << "  0. Kembali ke Menu Utama\n";
        cetakGaris(50, '-');
        pilihan = bacaIntRentang("  Pilihan [0-6]: ", 0, 6);

        switch (pilihan) {
            case 1: prosesPeminjaman(); jedaLayar(); break;
            case 2: prosesPengembalian(); jedaLayar(); break;
            case 3: tampilkanTabelTransaksi(true); jedaLayar(); break;
            case 4: tampilkanTabelTransaksi(false); jedaLayar(); break;
            case 5: ubahTransaksi(); jedaLayar(); break;
            case 6: hapusTransaksi(); jedaLayar(); break;
            case 0: break;
        }
    } while (pilihan != 0);
}

void tampilkanStatistikDanExport() {
    int totalEksemplar = 0;
    int totalDipinjamKali = 0;
    const Buku* bukuTerpopuler = nullptr;

    for (int i = 0; i < jumlahBuku; ++i) {
        totalEksemplar += daftarBuku[i].stokTotal;
        totalDipinjamKali += daftarBuku[i].kaliDipinjam;
        if (bukuTerpopuler == nullptr || daftarBuku[i].kaliDipinjam > bukuTerpopuler->kaliDipinjam) {
            bukuTerpopuler = &daftarBuku[i];
        }
    }

    int totalTersedia = hitungTotalStokRekursif(daftarBuku, jumlahBuku);
    int sedangDipinjam = totalEksemplar - totalTersedia;
    double rasioDipinjam = (totalEksemplar > 0)
        ? round((static_cast<double>(sedangDipinjam) / totalEksemplar) * 1000.0) / 10.0
        : 0.0;

    int transaksiAktif = 0;
    int transaksiTerlambat = 0;
    for (int i = 0; i < jumlahTransaksi; ++i) {
        if (!daftarTransaksi[i].sudahKembali) transaksiAktif++;
        if (daftarTransaksi[i].hariTerlambat > 0) transaksiTerlambat++;
    }

    int64_t totalDenda = hitungTotalDendaRekursif(daftarTransaksi, jumlahTransaksi);
    double rataDenda = (transaksiTerlambat > 0)
        ? ceil(static_cast<double>(totalDenda) / transaksiTerlambat)
        : 0.0;

    Tanggal hariIni = dapatkanTanggalHariIni();

    cout << "\n";
    cetakGaris(62, '=');
    cout << "  LAPORAN & STATISTIK PERPUSTAKAAN (" << formatTanggal(hariIni) << ")\n";
    cetakGaris(62, '=');
    cout << "  Jumlah Judul Buku          : " << jumlahBuku << " judul\n";
    cout << "  Total Eksemplar Koleksi    : " << totalEksemplar << " eksemplar\n";
    cout << "  Eksemplar Tersedia (Rek.)  : " << totalTersedia << " eksemplar\n";
    cout << "  Eksemplar Sedang Dipinjam  : " << sedangDipinjam << " eksemplar (" << rasioDipinjam << "%)\n";
    cout << "  Total Anggota Terdaftar    : " << jumlahAnggota << " orang\n";
    cout << "  Total Transaksi            : " << jumlahTransaksi << " (" << transaksiAktif << " aktif)\n";
    cout << "  Transaksi Terlambat        : " << transaksiTerlambat << " kali\n";
    cout << "  Total Denda Terkumpul(Rek.): " << formatRupiah(totalDenda) << "\n";
    cout << "  Rata-rata Denda Terlambat  : " << formatRupiah(static_cast<int64_t>(rataDenda)) << "\n";
    if (bukuTerpopuler != nullptr && bukuTerpopuler->kaliDipinjam > 0) {
        cout << "  Buku Terpopuler            : " << bukuTerpopuler->judul
             << " (" << bukuTerpopuler->kaliDipinjam << "x dipinjam)\n";
    } else {
        cout << "  Buku Terpopuler            : -\n";
    }
    cetakGaris(62, '=');

    cout << "  Export laporan ini ke file '" << FILE_LAPORAN << "'? (1 = Ya, 0 = Tidak): ";
    int exportOpsi = bacaIntRentang("", 0, 1);
    if (exportOpsi == 1) {
        ofstream out(FILE_LAPORAN);
        if (!out.is_open()) {
            cout << "  [!] Gagal membuat file laporan.\n";
            return;
        }
        out << "==============================================================\n";
        out << "  LAPORAN PERPUSTAKAAN - TANGGAL " << formatTanggal(hariIni) << "\n";
        out << "==============================================================\n";
        out << "Jumlah Judul Buku          : " << jumlahBuku << "\n";
        out << "Total Eksemplar Koleksi    : " << totalEksemplar << "\n";
        out << "Eksemplar Tersedia         : " << totalTersedia << "\n";
        out << "Eksemplar Sedang Dipinjam  : " << sedangDipinjam << " (" << rasioDipinjam << "%)\n";
        out << "Total Anggota Terdaftar    : " << jumlahAnggota << "\n";
        out << "Total Transaksi            : " << jumlahTransaksi << " (" << transaksiAktif << " aktif)\n";
        out << "Total Denda Terkumpul      : " << formatRupiah(totalDenda) << "\n";
        if (bukuTerpopuler != nullptr && bukuTerpopuler->kaliDipinjam > 0) {
            out << "Buku Terpopuler            : " << bukuTerpopuler->judul
                << " (" << bukuTerpopuler->kaliDipinjam << "x)\n";
        }
        out << "--------------------------------------------------------------\n";
        out << "DAFTAR KOLEKSI BUKU:\n";
        for (int i = 0; i < jumlahBuku; ++i) {
            out << "  [" << daftarBuku[i].id << "] " << daftarBuku[i].judul
                << " - " << daftarBuku[i].penulis
                << " (Stok: " << daftarBuku[i].stokTersedia << "/" << daftarBuku[i].stokTotal << ")\n";
        }
        out.close();
        cout << "  [OK] Laporan berhasil diekspor ke '" << FILE_LAPORAN << "'.\n";
    }
}

int main() {
    muatSemuaData();

    int pilihan = 0;
    do {
        Tanggal hariIni = dapatkanTanggalHariIni();
        cout << "\n";
        cetakGaris(56, '=');
        cout << "   SISTEM MANAJEMEN PERPUSTAKAAN & PEMINJAMAN BUKU\n";
        cout << "   Tanggal: " << formatTanggal(hariIni)
             << " | Buku: " << jumlahBuku
             << " | Anggota: " << jumlahAnggota << "\n";
        cetakGaris(56, '=');
        cout << "  1. Manajemen Buku (Tambah/Ubah/Hapus/Cari/Urutkan)\n";
        cout << "  2. Manajemen Anggota (Tambah/Ubah/Hapus/Cari)\n";
        cout << "  3. Transaksi Peminjaman & Pengembalian (CRUD)\n";
        cout << "  4. Laporan Statistik & Export File (.txt)\n";
        cout << "  5. Simpan Semua Data Sekarang\n";
        cout << "  0. Simpan & Keluar\n";
        cetakGaris(56, '-');
        pilihan = bacaIntRentang("  Pilih menu [0-5]: ", 0, 5);

        switch (pilihan) {
            case 1: menuBuku(); break;
            case 2: menuAnggota(); break;
            case 3: menuTransaksi(); break;
            case 4: tampilkanStatistikDanExport(); jedaLayar(); break;
            case 5:
                simpanSemuaData();
                cout << "  [OK] Semua data berhasil disimpan ke file.\n";
                jedaLayar();
                break;
            case 0:
                simpanSemuaData();
                cout << "\n  Data tersimpan. Terima kasih telah menggunakan sistem ini!\n";
                break;
        }
    } while (pilihan != 0);

    return 0;
}

