#include "raylib.h"
#include "raymath.h"
#include <stdio.h>
#include <stdlib.h>

// --- AYARLAR ---
#define MAKS_MERMI 5000
#define MAKS_DUSMAN 5000
#define MAKS_CAN 5 

#define OYUNCU_HIZI 350.0f
#define MERMI_HIZI 700.0f

// --- LEVEL AYARLARI ---
#define DUSMAN_HIZI 150.0f       
#define DUSMAN_HIZ_ARTISI 25.0f      
#define LEVEL_BASI_DUSMAN 10         
#define MAKS_LEVEL 50                
#define DUSMAN_DOGMA_SURESI 0.75f 

#define SKOR_DOSYASI "highscores.dat"

typedef enum {
    DURUM_MENU,
    DURUM_OYUN,
    DURUM_BITIS
} OyunEkrani;

// --- VERİ YAPILARI ---

typedef struct {
    Vector2 pozisyon;
    Vector2 yon;
    bool aktif;
    float yaricap;
    float donus;
} Mermi;

typedef struct {
    Vector2 pozisyon;
    bool aktif;
    float yaricap;
} Dusman;

typedef struct {
    Vector2 pozisyon;
    float yaricap;
    int puan;
    int enYuksekPuan;
    int kalanCan;
} Oyuncu;

typedef struct {
    Oyuncu oyuncu;
    Mermi mermiler[MAKS_MERMI];
    Dusman dusmanlar[MAKS_DUSMAN];
    float dogmaSayaci;
    
    OyunEkrani ekranDurumu; 

    int suankiLevel;
    int levelOldurulen;

    int enIyiSkorlar[5];

    Rectangle butonBasla;

    Texture2D resimOyuncu;
    Texture2D resimDusman;
    Texture2D resimMermi;
    Texture2D resimArkaplan;
    Texture2D resimKalp; 
    
    Sound sesAtes;
    Sound sesOlum; 
    Sound sesGameOver; 
    Music muzikArkaplan;
} OyunDurumu;


// --- YARDIMCI FONKSİYONLAR ---

void SkorlariSirala(int dizi[]) {
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5 - i; j++) {
            if (dizi[j] < dizi[j + 1]) {
                int gecici = dizi[j];
                dizi[j] = dizi[j + 1];
                dizi[j + 1] = gecici;
            }
        }
    }
}

void SkorlariYukle(int dizi[]) {
    FILE *dosya = fopen(SKOR_DOSYASI, "rb"); 
    if (dosya != NULL) {
        fread(dizi, sizeof(int), 5, dosya); 
        fclose(dosya);
    } else {
        for(int i=0; i<5; i++) dizi[i] = 0; 
    }
}

void YeniSkoruKaydet(int yeniSkor, int AnaDizi[]) {
    int geciciListe[6];
    for(int i=0; i<5; i++) geciciListe[i] = AnaDizi[i];
    geciciListe[5] = yeniSkor;
    SkorlariSirala(geciciListe);

    FILE *dosya = fopen(SKOR_DOSYASI, "wb"); 
    if (dosya != NULL) {
        fwrite(geciciListe, sizeof(int), 5, dosya);
        fclose(dosya);
        for(int i=0; i<5; i++) AnaDizi[i] = geciciListe[i];
    }
}

Vector2 RastgeleDogmaPozisyonuGetir() {
    int kenar = GetRandomValue(0, 3);
    Vector2 poz = {0};
    switch(kenar) {
        case 0: poz = (Vector2){ GetRandomValue(0, GetScreenWidth()), -50 }; break; 
        case 1: poz = (Vector2){ GetScreenWidth() + 50, GetRandomValue(0, GetScreenHeight()) }; break; 
        case 2: poz = (Vector2){ GetRandomValue(0, GetScreenWidth()), GetScreenHeight() + 50 }; break; 
        case 3: poz = (Vector2){ -50, GetRandomValue(0, GetScreenHeight()) }; break; 
    }
    return poz;
}

// --- OYUN YÖNETİMİ ---

void SahneyiTemizle(OyunDurumu *oyun) {
    oyun->oyuncu.pozisyon = (Vector2){ (float)GetScreenWidth()/2, (float)GetScreenHeight()/2 };
    for(int i=0; i<MAKS_MERMI; i++) oyun->mermiler[i].aktif = false;
    for(int i=0; i<MAKS_DUSMAN; i++) oyun->dusmanlar[i].aktif = false;
    oyun->dogmaSayaci = 0.0f; 
}

void OyunuSifirlaVeBaslat(OyunDurumu *oyun) {
    oyun->oyuncu.puan = 0;
    oyun->oyuncu.kalanCan = MAKS_CAN; 
    oyun->suankiLevel = 1;
    oyun->levelOldurulen = 0;
    oyun->ekranDurumu = DURUM_OYUN;
    
    StopSound(oyun->sesGameOver);
    PlayMusicStream(oyun->muzikArkaplan);
    
    SahneyiTemizle(oyun);
}

void OyuncuyuGuncelle(OyunDurumu *oyun, float deltaZaman) {
    Vector2 hareket = { 0 };
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) hareket.x += 1;
    if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) hareket.x -= 1;
    if (IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S)) hareket.y += 1;
    if (IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W)) hareket.y -= 1;

    if (Vector2Length(hareket) > 0) {
        hareket = Vector2Normalize(hareket);
        oyun->oyuncu.pozisyon = Vector2Add(oyun->oyuncu.pozisyon, Vector2Scale(hareket, OYUNCU_HIZI * deltaZaman));
    }
    
    oyun->oyuncu.pozisyon.x = Clamp(oyun->oyuncu.pozisyon.x, oyun->oyuncu.yaricap, GetScreenWidth() - oyun->oyuncu.yaricap);
    oyun->oyuncu.pozisyon.y = Clamp(oyun->oyuncu.pozisyon.y, oyun->oyuncu.yaricap, GetScreenHeight() - oyun->oyuncu.yaricap);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        PlaySound(oyun->sesAtes);
        for (int i = 0; i < MAKS_MERMI; i++) {
            if (!oyun->mermiler[i].aktif) {
                oyun->mermiler[i].aktif = true;
                oyun->mermiler[i].pozisyon = oyun->oyuncu.pozisyon;
                oyun->mermiler[i].yaricap = 25.0f;
                Vector2 hedefYon = Vector2Subtract(GetMousePosition(), oyun->oyuncu.pozisyon);
                oyun->mermiler[i].yon = Vector2Normalize(hedefYon);
                oyun->mermiler[i].donus = atan2f(oyun->mermiler[i].yon.y, oyun->mermiler[i].yon.x) * RAD2DEG;
                break;
            }
        }
    }
}

void MermileriGuncelle(OyunDurumu *oyun, float deltaZaman) {
    for (int i = 0; i < MAKS_MERMI; i++) {
        if (oyun->mermiler[i].aktif) {
            oyun->mermiler[i].pozisyon = Vector2Add(oyun->mermiler[i].pozisyon, Vector2Scale(oyun->mermiler[i].yon, MERMI_HIZI * deltaZaman));
            if (oyun->mermiler[i].pozisyon.x < 0 || oyun->mermiler[i].pozisyon.x > GetScreenWidth() ||
                oyun->mermiler[i].pozisyon.y < 0 || oyun->mermiler[i].pozisyon.y > GetScreenHeight()) {
                oyun->mermiler[i].aktif = false;
            }
        }
    }
}

void DusmanlariGuncelle(OyunDurumu *oyun, float deltaZaman) {
    // --- ZORLUK SABİTLEME ---
    int zorlukLeveli = (oyun->suankiLevel > 10) ? 10 : oyun->suankiLevel;

    // 1. Doğma Sıklığı
    float guncelDogmaSuresi = DUSMAN_DOGMA_SURESI - ((zorlukLeveli - 1) * 0.05f);
    if (guncelDogmaSuresi < 0.2f) guncelDogmaSuresi = 0.2f;

    // 2. Hız Hesabı 
    float guncelDusmanHizi = DUSMAN_HIZI + ((zorlukLeveli - 1) * DUSMAN_HIZ_ARTISI);

    oyun->dogmaSayaci += deltaZaman;
    if (oyun->dogmaSayaci >= guncelDogmaSuresi) {
        oyun->dogmaSayaci = 0;
        for (int i = 0; i < MAKS_DUSMAN; i++) {
            if (!oyun->dusmanlar[i].aktif) {
                oyun->dusmanlar[i].aktif = true;
                oyun->dusmanlar[i].pozisyon = RastgeleDogmaPozisyonuGetir();
                oyun->dusmanlar[i].yaricap = 45.0f;
                break;
            }
        }
    }

    for (int i = 0; i < MAKS_DUSMAN; i++) {
        if (oyun->dusmanlar[i].aktif) {
            Vector2 oyuncuyaYon = Vector2Normalize(Vector2Subtract(oyun->oyuncu.pozisyon, oyun->dusmanlar[i].pozisyon));
            oyun->dusmanlar[i].pozisyon = Vector2Add(oyun->dusmanlar[i].pozisyon, Vector2Scale(oyuncuyaYon, guncelDusmanHizi * deltaZaman));

            // --- ÇARPIŞMA KONTROLÜ ---
            if (CheckCollisionCircles(oyun->oyuncu.pozisyon, oyun->oyuncu.yaricap, oyun->dusmanlar[i].pozisyon, oyun->dusmanlar[i].yaricap)) {
                
                oyun->oyuncu.kalanCan--; 
                
                if (oyun->oyuncu.kalanCan > 0) {
                    PlaySound(oyun->sesOlum); 
                }

                if (oyun->oyuncu.kalanCan <= 0) {
                    StopMusicStream(oyun->muzikArkaplan); 
                    PlaySound(oyun->sesGameOver);        
                    
                    oyun->ekranDurumu = DURUM_BITIS;
                    YeniSkoruKaydet(oyun->oyuncu.puan, oyun->enIyiSkorlar);
                    oyun->oyuncu.enYuksekPuan = oyun->enIyiSkorlar[0];
                } else {
                    SahneyiTemizle(oyun); 
                }
            }

            for (int m = 0; m < MAKS_MERMI; m++) {
                if (oyun->mermiler[m].aktif) {
                    if (CheckCollisionCircles(oyun->mermiler[m].pozisyon, oyun->mermiler[m].yaricap, oyun->dusmanlar[i].pozisyon, oyun->dusmanlar[i].yaricap)) {
                        oyun->dusmanlar[i].aktif = false;
                        oyun->mermiler[m].aktif = false;
                        oyun->oyuncu.puan++;

                        oyun->levelOldurulen++;
                        if (oyun->levelOldurulen >= LEVEL_BASI_DUSMAN) {
                            if (oyun->suankiLevel < MAKS_LEVEL) {
                                oyun->suankiLevel++;
                                oyun->levelOldurulen = 0; 
                            }
                        }
                    }
                }
            }
        }
    }
}

void OyunuCiz(OyunDurumu *oyun) {
    BeginDrawing();
    ClearBackground(RAYWHITE); 
    DrawTexture(oyun->resimArkaplan, 0, 0, WHITE);
    int ekranGenislik = GetScreenWidth();
    int ekranYukseklik = GetScreenHeight();
    int ekranOrtaX = ekranGenislik / 2;
    int ekranOrtaY = ekranYukseklik / 2;

    // 1. MENU EKRANI
    if (oyun->ekranDurumu == DURUM_MENU) {
        DrawText("SHOOT OR DIE", ekranOrtaX - MeasureText("SHOOT OR DIE", 140)/2, 200, 150, WHITE);
        
        DrawText("--- EN IYI SKORLAR ---", ekranOrtaX - 225, 400, 40, GOLD);
        for (int i = 0; i < 5; i++) {
            DrawText(TextFormat("%d. %d", i + 1, oyun->enIyiSkorlar[i]), 
                      ekranOrtaX - 20, 475 + (i * 30), 30, PURPLE);
        }

        oyun->butonBasla = (Rectangle){ (float)ekranOrtaX - 100, (float)ekranOrtaY + 150, 250, 60 };
        bool hover = CheckCollisionPointRec(GetMousePosition(), oyun->butonBasla);
        Color butonRenk = hover ? GREEN : LIGHTGRAY;

        DrawRectangleRec(oyun->butonBasla, butonRenk);
        DrawRectangleLinesEx(oyun->butonBasla, 2, DARKGRAY);
        DrawText("BASLA", (int)oyun->butonBasla.x + 75, (int)oyun->butonBasla.y + 15, 30, DARKGREEN);
    } 
    
    // 2. OYUN EKRANI 
    else if (oyun->ekranDurumu == DURUM_OYUN) {
        
        DrawTexture(oyun->resimOyuncu, 
            (int)oyun->oyuncu.pozisyon.x - oyun->resimOyuncu.width/2, 
            (int)oyun->oyuncu.pozisyon.y - oyun->resimOyuncu.height/2, WHITE);
        
        Rectangle kaynakRec = { 0.0f, 0.0f, (float)oyun->resimMermi.width, (float)oyun->resimMermi.height };
        Vector2 merkez = { (float)oyun->resimMermi.width/2, (float)oyun->resimMermi.height/2 };

        for (int i = 0; i < MAKS_MERMI; i++) {
            if (oyun->mermiler[i].aktif) {
                Rectangle hedefRec = { oyun->mermiler[i].pozisyon.x, oyun->mermiler[i].pozisyon.y, (float)oyun->resimMermi.width, (float)oyun->resimMermi.height };
                DrawTexturePro(oyun->resimMermi, kaynakRec, hedefRec, merkez, oyun->mermiler[i].donus, WHITE);
            }
        }
        
        for (int i = 0; i < MAKS_DUSMAN; i++) {
            if (oyun->dusmanlar[i].aktif) 
                DrawTexture(oyun->resimDusman, 
                    (int)oyun->dusmanlar[i].pozisyon.x - oyun->resimDusman.width/2, 
                    (int)oyun->dusmanlar[i].pozisyon.y - oyun->resimDusman.height/2, WHITE);
        }

        DrawText(TextFormat("SKOR: %d", oyun->oyuncu.puan), 20, 40, 40, WHITE);
        DrawText(TextFormat("EN YÜKSEK: %d", oyun->enIyiSkorlar[0]), 20, 90, 40, GOLD);

        Color levelRenk = (oyun->suankiLevel == MAKS_LEVEL) ? RED : SKYBLUE;
        DrawText(TextFormat("LEVEL: %d", oyun->suankiLevel), 20, 140, 40, levelRenk);

        int kalpBaslangicX = 15;
        int kalpBaslangicY = 190;
        int kalpBosluk = 65; 

        for (int c = 0; c < oyun->oyuncu.kalanCan; c++) {
            DrawTexture(oyun->resimKalp, kalpBaslangicX + (c * kalpBosluk), kalpBaslangicY, WHITE);
        }
    } 
    
    // 3. BITIS EKRANI 
    else if (oyun->ekranDurumu == DURUM_BITIS) {
        DrawText("OYUN BITTI!", ekranOrtaX - 400, 100, 150, WHITE);
        DrawText(TextFormat("SENIN SKORUN: %d", oyun->oyuncu.puan), ekranOrtaX - 120, 300, 30, GREEN);
        DrawText(TextFormat("ULASILAN LEVEL: %d", oyun->suankiLevel), ekranOrtaX - 120, 330, 30, SKYBLUE);

        DrawText("--- EN IYI 5 SKOR ---", ekranOrtaX - 250, 390, 50, GOLD);
        for (int i = 0; i < 5; i++) {
            Color renk = RAYWHITE;
            if (oyun->enIyiSkorlar[i] == oyun->oyuncu.puan && oyun->oyuncu.puan != 0) renk = GREEN;
            
            DrawText(TextFormat("%d. %d", i + 1, oyun->enIyiSkorlar[i]), 
                      ekranOrtaX - 30, 460 + (i * 30), 30, renk);
        }

        DrawText("Tekrar Oynamak Için [SPACE]", ekranOrtaX - 270, 650, 40, GRAY);
        DrawText("Menüye Dönmek Için [M]", ekranOrtaX - 200, 700, 40, DARKBLUE);
        DrawText("Çikmak Için [ESC]", ekranOrtaX - 140, 750, 40, RED); 
    }

    EndDrawing();
}

int main(void) {
    InitWindow(1280, 720, "SHOOT OR DIE");
    
    int monitor = GetCurrentMonitor();
    SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
    ToggleFullscreen();

    InitAudioDevice();
    SetTargetFPS(60);

    OyunDurumu oyun = {0};
    
    SkorlariYukle(oyun.enIyiSkorlar);
    oyun.oyuncu.enYuksekPuan = oyun.enIyiSkorlar[0];
    
    oyun.ekranDurumu = DURUM_MENU; 

    // --- RESİM YÜKLEMELERİ ---
    oyun.resimOyuncu   = LoadTexture("resources/img/anaoyuncu.png");
    oyun.resimDusman   = LoadTexture("resources/img/dusman.png");
    oyun.resimMermi    = LoadTexture("resources/img/mermi.png");
    oyun.resimArkaplan = LoadTexture("resources/img/arkaplan.png");
    oyun.resimKalp     = LoadTexture("resources/img/kalp.png");
    
    // --- SES YÜKLEMELERİ ---
    oyun.sesAtes       = LoadSound("resources/audio/mermisesi.wav");
    oyun.sesOlum       = LoadSound("resources/audio/olum.mp3"); 
    oyun.sesGameOver   = LoadSound("resources/audio/gameover.mp3"); 
    oyun.muzikArkaplan = LoadMusicStream("resources/audio/arkaplanmuzik.mp3"); 
    
    PlayMusicStream(oyun.muzikArkaplan); 
    SetMusicVolume(oyun.muzikArkaplan, 0.05f);
  
    oyun.oyuncu.yaricap = 70.0f; 
    oyun.resimOyuncu.width = 540;  
    oyun.resimOyuncu.height = 295;

    oyun.resimDusman.width = 100; oyun.resimDusman.height = 100;
    oyun.resimMermi.width = 55;   oyun.resimMermi.height = 55;
    
    oyun.resimKalp.width = 60;
    oyun.resimKalp.height = 60; 

    while (!WindowShouldClose()) {
        UpdateMusicStream(oyun.muzikArkaplan);
        float deltaZaman = GetFrameTime(); 
        
        if (oyun.ekranDurumu == DURUM_MENU) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (CheckCollisionPointRec(GetMousePosition(), oyun.butonBasla)) {
                    OyunuSifirlaVeBaslat(&oyun);
                }
            }
            if (IsKeyPressed(KEY_ENTER)) {
                OyunuSifirlaVeBaslat(&oyun);
            }
        }
        else if (oyun.ekranDurumu == DURUM_OYUN) {
            OyuncuyuGuncelle(&oyun, deltaZaman);
            MermileriGuncelle(&oyun, deltaZaman);
            DusmanlariGuncelle(&oyun, deltaZaman);
        }
        else if (oyun.ekranDurumu == DURUM_BITIS) {
            if (IsKeyPressed(KEY_SPACE)) {
                OyunuSifirlaVeBaslat(&oyun);
            }
            if (IsKeyPressed(KEY_M)) {
                StopSound(oyun.sesGameOver);
                PlayMusicStream(oyun.muzikArkaplan);
                oyun.ekranDurumu = DURUM_MENU;
            }
            if (IsKeyPressed(KEY_ESCAPE)) {
                break;
            }
        }
        
        OyunuCiz(&oyun);
    }

    UnloadTexture(oyun.resimOyuncu);
    UnloadTexture(oyun.resimDusman);
    UnloadTexture(oyun.resimMermi);
    UnloadTexture(oyun.resimArkaplan);
    UnloadTexture(oyun.resimKalp);
    
    UnloadSound(oyun.sesAtes);
    UnloadSound(oyun.sesOlum);
    UnloadSound(oyun.sesGameOver); 
    UnloadMusicStream(oyun.muzikArkaplan);

    CloseAudioDevice();
    CloseWindow();
    return 0;
}