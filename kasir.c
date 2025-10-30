    #include <stdio.h>
    #include <string.h>
    #include <stdlib.h>
    #include "cJSON.h"
    //nama : Andhika Machri Maulana Still Learning

    int auth(const char *filename, const char *inptusername, const char *inptpassword, char *roles){
        FILE *adm = fopen("admin.json", "r");
        if(!adm){
            printf("File tidak ditemukan");
            return 0;
        }
        
        //menyiapkan panjang lokasi
        fseek(adm, 0, SEEK_END);
        long len = ftell(adm);
        rewind(adm);

        //masukkan data
        char *data = malloc(len + 1);
        fread(data, 1, len, adm);
        data[len] = '\0';
        fclose(adm);

        cJSON *root = cJSON_Parse(data);
        if (!root) {
            fprintf(stderr, "Gagal parse JSON\n");
            free(data);
            return 0;
        }

        //cek data bentuk array/bukan?, kalo bukan maka menampilkan log error, data kembali dibersihkan
        cJSON *admins = cJSON_GetObjectItem(root, "admins");
        if(!admins || !cJSON_IsArray(admins)){
            fprintf(stderr, "Bagian Admin tak ditemukan\n");
            cJSON_Delete(root);
            free(data);
            return 0;
        }

        //cek satu satu buat login
        int size = cJSON_GetArraySize(admins);
        for (int i = 0; i < size; i++) {
            cJSON *item = cJSON_GetArrayItem(admins, i);
            cJSON *jusername = cJSON_GetObjectItem(item, "username");
            cJSON *jpassword = cJSON_GetObjectItem(item, "password");
            cJSON *jrole = cJSON_GetObjectItem(item, "role");

            if (jusername && jpassword &&
                strcmp(jusername->valuestring, inptusername) == 0 &&
                strcmp(jpassword->valuestring, inptpassword) == 0) {
                
                if (roles && jrole && jrole->valuestring){
                    strncpy(roles, jrole->valuestring, 49);
                    roles[49]= '\0';
                }

                cJSON_Delete(root);
                free(data);
                return 1; 
            }
        }

        cJSON_Delete(root);
        free(data);
        return 0;
    }

    void tampilkan_barang(const char *filename) {
        FILE *fp = fopen(filename, "r");
        if (!fp) {
            printf("Gagal membuka file %s\n", filename);
            return;
        }
        // sama kaya sebelumnya
        fseek(fp, 0, SEEK_END);
        long len = ftell(fp);
        rewind(fp);

        char *data = malloc(len + 1);
        fread(data, 1, len, fp);
        data[len] = '\0';
        fclose(fp);

        //parsing
        cJSON *root = cJSON_Parse(data);
        if (!root) {
            printf("Gagal parse JSON!\n");
            free(data);
            return;
        }

        cJSON *items = cJSON_GetObjectItem(root, "items");
        if (!cJSON_IsArray(items)) {
            printf("Data barang tidak valid!\n");
            cJSON_Delete(root);
            free(data);
            return;
        }
        //loop semua list
        printf("==============================================================================\n");
        printf("=========== SELAMAT DATANG, BERIKUT ADALAH BARANG YANG ADA DI TOKO ===========\n");
        printf("==============================================================================\n");
        printf("| %-6s | %-25s | %-15s | %-8s | %-8s |\n", "ID", "Nama Barang", "Kategori", "Harga", "Stock");
        printf("==============================================================================\n");

        int n = cJSON_GetArraySize(items);
        for (int i = 0; i < n; i++) {
            cJSON *item = cJSON_GetArrayItem(items, i);
            const char *id = cJSON_GetObjectItem(item, "id")->valuestring;
            const char *name = cJSON_GetObjectItem(item, "name")->valuestring;
            const char *category = cJSON_GetObjectItem(item, "category")->valuestring;
            int price = cJSON_GetObjectItem(item, "price")->valueint;
            int stock = cJSON_GetObjectItem(item, "stock")->valueint;

            printf("| %-6s | %-25s | %-15s | %-8d | %-8d |\n", id, name, category, price, stock);
        }
        printf("==============================================================================\n");

        cJSON_Delete(root);
        free(data);
    }

    void transaksi_barang() {
        int pilihMenu = 0;
        do {
            FILE *trx = fopen("item.json", "r");
            if (!trx) {
                printf("Gagal memuat data barang\n");
                return;
            }

            fseek(trx, 0, SEEK_END);
            long len = ftell(trx);
            rewind(trx);

            char *data = malloc(len + 1);
            fread(data, 1, len, trx);
            data[len] = '\0';
            fclose(trx);


            cJSON *root = cJSON_Parse(data);
            if (!root) {
                printf("Gagal parse JSON!\n");
                free(data);
                return;
            }

            cJSON *items = cJSON_GetObjectItem(root, "items");
            if (!items || !cJSON_IsArray(items)) {
                printf("Data items tidak ditemukan!\n");
                cJSON_Delete(root);
                free(data);
                return;
            }

            char lanjut = 'y';
            int TotalBelanja = 0;

            tampilkan_barang("item.json");

            printf("\n==================================\n");
            printf("        TRANSAKSI BARU\n");
            printf("==================================\n");

            // simpan detail transaksi sementara
            struct {
                char name[100];
                int qty;
                int harga;
                int subtotal;
            } pembelian[100];

            int jumlahBarang = 0;

            while (lanjut == 'y' || lanjut == 'Y') {
                char inputID[10];
                int qty;
                printf("\nMasukkan ID barang: ");
                scanf("%s", inputID);
                printf("Banyak item yang dibeli: ");
                scanf("%d", &qty);

                int ditemukan = 0;
                int size = cJSON_GetArraySize(items);

                for (int i = 0; i < size; i++) {
                    cJSON *item = cJSON_GetArrayItem(items, i);
                    cJSON *id = cJSON_GetObjectItem(item, "id");
                    cJSON *name = cJSON_GetObjectItem(item, "name");
                    cJSON *price = cJSON_GetObjectItem(item, "price");
                    cJSON *stock = cJSON_GetObjectItem(item, "stock");

                    if (id && strcmp(id->valuestring, inputID) == 0) {
                        ditemukan = 1;
                        if (stock->valueint < qty) {
                            printf("Stok tidak cukup! Stok tersedia: %d\n", stock->valueint);
                        } else {
                            int subtotal = price->valueint * qty;
                            TotalBelanja += subtotal;
                            cJSON_SetNumberValue(stock, stock->valueint - qty);

                            // simpan ke daftar pembelian
                            strcpy(pembelian[jumlahBarang].name, name->valuestring);
                            pembelian[jumlahBarang].qty = qty;
                            pembelian[jumlahBarang].harga = price->valueint;
                            pembelian[jumlahBarang].subtotal = subtotal;
                            jumlahBarang++;

                            printf(" %s x%d = Rp %d\n", name->valuestring, qty, subtotal);
                        }
                        break;
                    }
                }

                if (!ditemukan) {
                    printf("Barang dengan ID %s tidak ditemukan!\n", inputID);
                }

                printf("\nTambah barang lain? (y/n): ");
                scanf(" %c", &lanjut);
            }

            // tampilkan rincian transaksi
            printf("\n======================================================\n");
            printf("                   RINCIAN PEMBELIAN\n");
            printf("======================================================\n");
            printf("%-25s %-8s %-10s %-10s\n", "Nama Barang", "Qty", "Harga", "Subtotal");
            printf("------------------------------------------------------\n");

            for (int i = 0; i < jumlahBarang; i++) {
                printf("%-25s %-8d %-10d %-10d\n",
                    pembelian[i].name,
                    pembelian[i].qty,
                    pembelian[i].harga,
                    pembelian[i].subtotal);
            }

            printf("------------------------------------------------------\n");
            printf("Total Belanja: Rp %d\n", TotalBelanja);
            printf("======================================================\n");

            // simpan perubahan stok ke file
            char *updatedJSON = cJSON_Print(root);
            trx = fopen("item.json", "w");
            if (trx) {
                fputs(updatedJSON, trx);
                fclose(trx);
            }

            // bersihkan memori
            free(data);
            free(updatedJSON);
            cJSON_Delete(root);

            // tanya apakah mau transaksi baru
            printf("\n1. Transaksi baru\n");
            printf("2. Keluar dari menu transaksi\n");
            printf("Pilih: ");
            scanf("%d", &pilihMenu);

        } while (pilihMenu == 1);

        printf("\nKembali ke menu utama...\n");
    }




    char* baca_file(const char *filename){
        FILE *fop = fopen(filename, "r");

        if(!fop) return NULL;

        fseek(fop, 0, SEEK_END);
        long len = ftell(fop);
        rewind(fop);

        char *data = malloc(len+1);
        fread(data, 1, len, fop);
        data[len] = '\0';

        fclose(fop);
        return data;
    }

    void tulis_file(const char *filename, const char *data){
        FILE *fop = fopen(filename, "w");
        if(!fop){
            printf("Gagal menulis data\n");
        }
        fputs(data, fop);
        fclose(fop);
    }

    void buat_item(const char *filename){
        char *data = baca_file(filename);
        if (!data)
        {
            printf("File tidak ditemukan");
            return;
        }

        cJSON *barang = cJSON_Parse(data);
        cJSON *items = cJSON_GetObjectItem(barang, "items");

        char id[10], name[100], category[50];
        int price, stock;

        printf("\nMasukkan ID barang baru: ");
        scanf("%s", id);
        printf("Nama barang: ");
        getchar(); // clear buffer
        fgets(name, sizeof(name), stdin);
        name[strcspn(name, "\n")] = '\0';
        printf("Kategori: ");
        scanf("%s", category);
        printf("Harga: ");
        scanf("%d", &price);
        printf("Stok: ");
        scanf("%d", &stock);

        //buat objek
        cJSON *itembaru = cJSON_CreateObject();
        cJSON_AddStringToObject(itembaru, "id", id);
        cJSON_AddStringToObject(itembaru, "name", name);
        cJSON_AddStringToObject(itembaru, "category", category);
        cJSON_AddNumberToObject(itembaru, "price", price);
        cJSON_AddNumberToObject(itembaru, "stock", stock);
        
        cJSON_AddItemToArray(items, itembaru);

        char *tambah = cJSON_Print(barang);
        tulis_file(filename, tambah);
        printf("Barang baru berhasil ditambahkan!\n");
        free(data);
        free(tambah);
        cJSON_Delete(barang);
    }

    void edit_barang(const char *filename){
        char *data = baca_file(filename);
        if(!data) return;

        cJSON *barang = cJSON_Parse(data);
        cJSON *items = cJSON_GetObjectItem(barang, "items");

        char idCari[10];
        printf("\nMasukkan ID barang yang ingin diupdate: ");
        scanf("%s", idCari);

        int found = 0;
        int size = cJSON_GetArraySize(items);

        for (int i = 0; i < size; i++)
        {
            cJSON *item = cJSON_GetArrayItem(items, i);
            cJSON *id = cJSON_GetObjectItem(item, "id");

            if(id && strcmp(id->valuestring, idCari) == 0 ){
                found = 1;
                char name[100], category[50];
                int price, stock;

                
                printf("Nama baru (kosongkan jika tidak diubah): ");
                int c;
                while ((c = getchar()) != '\n' && c != EOF);
                fgets(name, sizeof(name), stdin);
                name[strcspn(name, "\n")] = '\0';

                if(strlen(name) > 0)
                    cJSON_ReplaceItemInObject(item, "name", cJSON_CreateString(name));
                
                printf("Kategori baru (kosongkan jika tidak diubah): ");
                fgets(category, sizeof(category), stdin);
                category[strcspn(category, "\n")]= '\0';

                if(strlen(category) > 0)
                    cJSON_ReplaceItemInObject(item, "category", cJSON_CreateString(category));

                printf("Harga baru (isi 0 jika tidak diubah): ");
                scanf("%d", &price);
                if(price>0)
                    cJSON_ReplaceItemInObject(item, "price", cJSON_CreateNumber(price));
                
                printf("Harga baru (isi -1 jika tidak diubah): ");
                scanf("%d", &stock);
                if(stock>=0)
                    cJSON_ReplaceItemInObject(item, "stock", cJSON_CreateNumber(stock));

                break;
            }
        }

        if(found){
            char *update = cJSON_Print(barang);
            tulis_file(filename, update);
            printf("Data barang berhasil diperbarui!\n");
            free(update);
        } else {
        printf("Barang dengan ID %s tidak ditemukan.\n", idCari);
        }

        free(data);
        cJSON_Delete(barang);
            
    }
    void hapus_barang(const char *filename){
        char *data = baca_file(filename);
        if (!data)return;

        cJSON *barang = cJSON_Parse(data);
        cJSON *items = cJSON_GetObjectItem(barang, "items");

        char idCari[10];
        printf("\nMasukkan ID barang yang ingin dihapus: ");
        scanf("%s", idCari);

        int found = 0;
        int size = cJSON_GetArraySize(items);

        for (int  i = 0; i < size; i++)
        {
            cJSON *item = cJSON_GetArrayItem(items, i);
            cJSON *id = cJSON_GetObjectItem(item, "id");

            if (id && strcmp(id->valuestring, idCari) == 0)
            {
                cJSON_DeleteItemFromArray(items, i);
                found = 1;
                break;
            }
            
        }
        if (found)
        {
            char *update = cJSON_Print(barang);
            tulis_file(filename, update);
            printf("Barang dengan ID %s berhasil dihapus!\n", idCari);
            free(update);
        }else{
            printf("Barang tak ditemukan\n");
        }
        free(data);
        cJSON_Delete(barang);
        
    }
    
    int kelolaBarang(){
        int pilihan;
        do
        {
            tampilkan_barang("item.json");
            printf("\n=== Apa yang ingin anda lakukan? ===\n");
            printf("1. Tambah Barang\n");
            printf("2. Ubah Barang\n");
            printf("3. Hapus Barang\n");
            printf("4. Kembali\n");
            printf("Pilih: ");
            scanf("%d", &pilihan);

            switch (pilihan)
            {
            case 1:buat_item("item.json");
                break;
            case 2:edit_barang("item.json");
                break;
            case 3:hapus_barang("item.json");
                break;
            
            default:
                break;
            }
        } while (pilihan != 4);
        return 0;
    }

    void tampil_admin(){
        char *data = baca_file("admin.json");
        if(!data){
            printf("Gagal memuad data admin!\n");
            return;
        }

        cJSON *root = cJSON_Parse(data);
        cJSON *admins = cJSON_GetObjectItem(root, "admins");
        
        if (!admins || !cJSON_IsArray(admins))
        {
            printf("Data admin tidak valid!\n");
            cJSON_Delete(root);
            free(data);
            return;
        }
        
        printf("\n===============================================================================================================\n");
        printf("| %-3s | %-25s | %-12s | %-12s | %-25s | %-15s |\n",
            "ID", "Nama Lengkap", "Username", "Role", "Email", "No HP");
        printf("---------------------------------------------------------------------------------------------------------------\n");

        int size = cJSON_GetArraySize(admins);
        for (int i = 0; i < size; i++) {
            cJSON *a = cJSON_GetArrayItem(admins, i);
            cJSON *jid = cJSON_GetObjectItem(a, "id");
            cJSON *jnama = cJSON_GetObjectItem(a, "nama");
            cJSON *juser = cJSON_GetObjectItem(a, "username");
            cJSON *jrole = cJSON_GetObjectItem(a, "role");
            cJSON *jemail = cJSON_GetObjectItem(a, "email");
            cJSON *jnohp = cJSON_GetObjectItem(a, "no_hp");

            printf("| %-3d | %-25s | %-12s | %-12s | %-25s | %-15s |\n",
                jid->valueint,
                jnama->valuestring,
                juser->valuestring,
                jrole->valuestring,
                jemail->valuestring,
                jnohp->valuestring);
        }
        printf("===============================================================================================================\n");

        free(data);
        cJSON_Delete(root);
    }
    void tambah_admin() {
        char *data = baca_file("admin.json");
        if (!data) {
            printf("Gagal memuat data admin!\n");
            return;
        }

        cJSON *root = cJSON_Parse(data);
        cJSON *admins = cJSON_GetObjectItem(root, "admins");

        if (!admins || !cJSON_IsArray(admins)) {
            printf("Data admin tidak valid!\n");
            cJSON_Delete(root);
            free(data);
            return;
        }

        cJSON *NewAdm = cJSON_CreateObject();

        int id;
        char nama[100], username[50], password[50], role[50], email[100], no_hp[20];

        printf("Masukkan ID baru: ");
        scanf("%d", &id);
        getchar();

        printf("Nama lengkap: ");
        fgets(nama, sizeof(nama), stdin);
        nama[strcspn(nama, "\n")] = '\0';

        printf("Username: ");
        fgets(username, sizeof(username), stdin);
        username[strcspn(username, "\n")] = '\0';

        printf("Password: ");
        fgets(password, sizeof(password), stdin);
        password[strcspn(password, "\n")] = '\0';

        printf("Role: ");
        fgets(role, sizeof(role), stdin);
        role[strcspn(role, "\n")] = '\0';

        printf("Email: ");
        fgets(email, sizeof(email), stdin);
        email[strcspn(email, "\n")] = '\0';

        printf("No HP: ");
        fgets(no_hp, sizeof(no_hp), stdin);
        no_hp[strcspn(no_hp, "\n")] = '\0';

        cJSON_AddNumberToObject(NewAdm, "id", id);
        cJSON_AddStringToObject(NewAdm, "nama", nama);
        cJSON_AddStringToObject(NewAdm, "username", username);
        cJSON_AddStringToObject(NewAdm, "password", password);
        cJSON_AddStringToObject(NewAdm, "role", role);
        cJSON_AddStringToObject(NewAdm, "email", email);
        cJSON_AddStringToObject(NewAdm, "no_hp", no_hp);

        cJSON_AddItemToArray(admins, NewAdm);

        char *newData = cJSON_Print(root);
        tulis_file("admin.json", newData);

        printf(" Admin baru berhasil ditambahkan!\n");

        free(newData);
        free(data);
        cJSON_Delete(root);
    }
    void update_admin() {
        char *data = baca_file("admin.json");
        if (!data) {
            printf("Gagal memuat data admin!\n");
            return;
        }

        cJSON *root = cJSON_Parse(data);
        cJSON *admins = cJSON_GetObjectItem(root, "admins");

        int idCari;
        printf("Masukkan ID admin yang ingin diupdate: ");
        scanf("%d", &idCari);
        getchar();

        int size = cJSON_GetArraySize(admins);
        int found = 0;
        for (int i = 0; i < size; i++) {
            cJSON *item = cJSON_GetArrayItem(admins, i);
            cJSON *jsonid = cJSON_GetObjectItem(item, "id");

            if (jsonid && jsonid->valueint == idCari) {
                char nama[100], email[100], no_hp[18];
                printf("Nama baru (kosongkan jika tidak diubah): ");
                fgets(nama, sizeof(nama), stdin);
                nama[strcspn(nama, "\n")] = '\0';

                printf("Email baru (kosongkan jika tidak diubah): ");
                fgets(email, sizeof(email), stdin);
                email[strcspn(email, "\n")] = '\0';
                
                printf("No telp baru (kosongkan jika tidak diubah): ");
                fgets(no_hp, sizeof(no_hp), stdin);
                no_hp[strcspn(no_hp, "\n")] = '\0';

                if (strlen(nama) > 0)
                    cJSON_ReplaceItemInObject(item, "nama", cJSON_CreateString(nama));
                if (strlen(email) > 0)
                    cJSON_ReplaceItemInObject(item, "email", cJSON_CreateString(email));
                if (strlen(no_hp) > 0)
                    cJSON_ReplaceItemInObject(item, "no_hp", cJSON_CreateString(no_hp));

                char *newData = cJSON_Print(root);
                tulis_file("admin.json", newData);

                printf("Data admin berhasil diupdate!\n");
                found = 1;
                free(newData);
                break;
            }
        }
        if (!found) {
            printf("ID admin tidak ditemukan!\n");
        }

        free(data);
        cJSON_Delete(root);
    }
    void hapus_admin(){
        char *data = baca_file("admin.json");
        if (!data) {
            printf("Gagal memuat data admin!\n");
            return;
        }

        cJSON *root = cJSON_Parse(data);
        cJSON *admins = cJSON_GetObjectItem(root, "admins");

        int idCari;
        printf("Masukkan ID admin yang ingin dihapus ");
        scanf("%d", &idCari);
        while (getchar() != '\n');
        int size = cJSON_GetArraySize(admins);
        int found = 0;
        for (int i = 0; i < size; i++)
        {
            cJSON *item = cJSON_GetArrayItem(admins, i);
            if (cJSON_GetObjectItem(item, "id")->valueint == idCari)
            {
                cJSON_DeleteItemFromArray(admins, i);
                char *newData = cJSON_Print(root);
                tulis_file("admin.json", newData);
                printf("Admin berhasil dihapus!\n");

                free(newData);
                break;
            }
            
        }
        free(data);
        cJSON_Delete(root);
    }

    void kelola_admin() {
        int pilih;
        do {
            printf("\n=== MENU KELOLA ADMIN ===\n");
            printf("1. Tampilkan semua admin\n");
            printf("2. Tambah admin baru\n");
            printf("3. Update admin\n");
            printf("4. Hapus admin\n");
            printf("5. Kembali ke menu utama\n");
            printf("Pilih: ");
            scanf("%d", &pilih);
            getchar();

            switch (pilih) {
                case 1: tampil_admin(); break;
                case 2: tambah_admin(); break;
                case 3: update_admin(); break;
                case 4: hapus_admin(); break;
                case 5: printf("Kembali ke menu utama...\n"); break;
                default: printf("Pilihan tidak valid!\n");
            }
        } while (pilih != 5);
    }


    
    int menuUtama(const char *roles) {
        int pilihmenu;
        printf("\nHALO!, Apa yang ingin anda lakukan saat ini?\n");
        printf("1. Kelola data barang\n");
        printf("2. Lakukan transaksi\n");
        if (strcmp(roles, "supervisor")==0)
        {
            printf("3. Kelola admin\n");
            printf("4. Keluar\n");
        }else{
            printf("3. Keluar\n");
        }
        
        printf("Ketik disini: ");
        scanf("%d", &pilihmenu);

        if (pilihmenu == 1) {
            kelolaBarang();
        }
        else if (pilihmenu == 2) {
            transaksi_barang();
        }
        else if (pilihmenu == 3) {
            if (strcmp(roles, "supervisor") == 0) {
                kelola_admin();
            } else {
                printf("\nKeluar dari sistem\n");
                return 0;
            }
        }
        else if (pilihmenu == 4 && strcmp(roles, "supervisor") == 0) {
            printf("\nKeluar dari sistem\n");
            return 0;
        }
        else {
            printf("\nPilihan tidak valid!\n");
        }
            

        return 1; 
    }
int main() {
    char inptusername[50];
    char inptpassword[50], roles[50];
    int loginSucces = 0;
    int pilihmenu;
    const char *file = "admin.json";

    do
    {
        printf("=== LOGIN KASIR ===\n");
        printf("Username: ");
        scanf("%49s", inptusername);
        
        printf("Password: ");
        scanf("%49s", inptpassword);
        
        if (auth(file, inptusername, inptpassword, roles)) {
            printf("\nLogin berhasil\n\n");
            loginSucces = 1;
        }else
        {
            
            printf("\nLogin gagal coba lagi\n\n");
        }
        
    } while (!loginSucces);
    

    printf("SELAMAT DATANG %s", inptusername);
    
    int jalan;
    do {
        jalan = menuUtama(roles);
    } while (jalan == 1);

    printf("\nProgram selesai. Terima kasih!\n");
    return 0;
    
}