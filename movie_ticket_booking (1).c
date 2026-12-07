/*
 ============================================================
  README  -  MOVIE TICKET BOOKING SYSTEM
 ============================================================
  Loyiha turi : Individual (jamoa bo'lsa: ism, student ID, rol)
  Muallif     : Toshbekov Dostonbek   Student ID: 202605104

  MAQSAD
    C asoslarini amaliyotda qo'llash: kinoteatrda o'rindiq
    band qilish va bekor qilish dasturi.

  ASOSIY IMKONIYATLAR
    1) Kinolar ro'yxati (vaqt, narx, bo'sh joylar)
    2) O'rindiqlar xaritasi (yashil = bo'sh, qizil = band)
    3) 1-4 ta chipta band qilish + chipta cheki
    4) Bron ID bo'yicha bekor qilish
    5) Barcha bronlar va umumiy narx

  ISHLATILGAN C TUSHUNCHALARI
    - O'zgaruvchilar, ma'lumot turlari, operatorlar
    - printf(), fgets() + strtol() orqali kiritish
    - if/else, switch
    - for, while, do-while
    - Massivlar (3D o'rindiqlar massivi) va satrlar
    - Funksiyalar: bookTicket, cancelTicket, showSeats, ...
    - Struktura (Movie, Booking) va pointerlar (qo'shimcha)

  ISHGA TUSHIRISH
    Visual Studio: bo'sh C loyiha -> shu faylni qo'shish -> Ctrl+F5
    GCC:  gcc movie_ticket_booking.c -o movie
          ./movie

  AI ISHLATILISHI
    Claude/ChatGPT - dastur tuzilmasi, menyu dizayni, kiritishni
    tekshirish va README yozishda yordam. Kodni o'zim kompilyatsiya
    qilib sinadim va qanday ishlashini tushunaman.

  MUAMMOLAR VA YECHIMLAR
    - Harf kiritilsa dastur qulashi -> fgets() + strtol()
    - "B4" kabi joy kodi -> qator/ustun indeksiga aylantirildi
    - Bekor qilish -> o'rindiq massivda yana bo'sh qilib belgilanadi

  XULOSA
    (2-3 gapda nimani o'rganganingizni yozing.)
 ============================================================
*/

#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>
#endif

/* ---------- Konstantalar ---------- */
#define MOVIES    3     /* kinolar soni            */
#define ROWS      5     /* qatorlar (A-E)          */
#define COLS      8     /* ustunlar (1-8)          */
#define MAX_BOOK  100   /* maksimal bronlar soni   */

/* ANSI ranglar */
#define RESET   "\033[0m"
#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define CYAN    "\033[1;36m"
#define MAGENTA "\033[1;35m"

/* ---------- Strukturalar ---------- */
typedef struct {
    char name[40];
    char time[8];
    int  price;          /* bitta chipta narxi */
} Movie;

typedef struct {
    int  id;
    int  movie;
    int  row, col;
    char customer[30];
    int  active;         /* 1 = faol, 0 = bekor qilingan */
} Booking;

/* ---------- Global ma'lumotlar ---------- */
Movie movies[MOVIES] = {
    { "Avengers: Endgame", "14:00", 50000 },
    { "Interstellar",      "17:30", 45000 },
    { "Inside Out 2",      "20:00", 40000 }
};

int     seats[MOVIES][ROWS][COLS];   /* 0 = bo'sh, 1 = band */
Booking bookings[MAX_BOOK];
int     bookingCount = 0;
int     nextId = 1001;

/* ---------- Yordamchi funksiyalar ---------- */

/* Windows konsolida ranglarni yoqish */
void enableColors(void) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(h, &mode);
    SetConsoleMode(h, mode | 0x0004);   /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */
#endif
}

void clearScreen(void) {
    printf("\033[2J\033[H");
}

/* Satrni xavfsiz o'qish */
void readLine(char *buf, int size) {
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    buf[strcspn(buf, "\n")] = '\0';
}

/* Butun son o'qish (xato kiritishdan himoya) */
int readInt(const char *prompt) {
    char line[50];
    char *end;
    long v;
    while (1) {
        printf("%s", prompt);
        readLine(line, sizeof(line));
        v = strtol(line, &end, 10);
        if (end != line && *end == '\0') return (int)v;
        printf(RED "  Xato! Iltimos, son kiriting.\n" RESET);
    }
}

void pauseScreen(void) {
    printf("\n  Davom etish uchun Enter bosing...");
    char tmp[10];
    readLine(tmp, sizeof(tmp));
}

void printTitle(void) {
    printf(CYAN);
    printf("  ==========================================\n");
    printf("  |   " YELLOW "*  MOVIE TICKET BOOKING SYSTEM  *" CYAN "   |\n");
    printf("  ==========================================\n" RESET);
}

/* "B4" kabi kodni qator/ustunga aylantirish */
int parseSeat(const char *s, int *r, int *c) {
    if (strlen(s) < 2) return 0;
    *r = toupper((unsigned char)s[0]) - 'A';
    *c = atoi(s + 1) - 1;
    if (*r < 0 || *r >= ROWS || *c < 0 || *c >= COLS) return 0;
    return 1;
}

int countFreeSeats(int m) {
    int r, c, free_cnt = 0;
    for (r = 0; r < ROWS; r++)
        for (c = 0; c < COLS; c++)
            if (seats[m][r][c] == 0) free_cnt++;
    return free_cnt;
}

/* ---------- Asosiy funksiyalar ---------- */

void showMovies(void) {
    int i;
    printf("\n  " MAGENTA "No  Kino                    Vaqt    Narx       Bo'sh joy\n" RESET);
    printf("  ----------------------------------------------------------\n");
    for (i = 0; i < MOVIES; i++) {
        printf("  %d   %-22s  %-6s  %6d so'm  %2d/%d\n",
               i + 1, movies[i].name, movies[i].time,
               movies[i].price, countFreeSeats(i), ROWS * COLS);
    }
}

void showSeats(int m) {
    int r, c;
    printf("\n  " YELLOW "%s (%s)\n" RESET, movies[m].name, movies[m].time);
    printf("\n            " CYAN "~~~~~~~~ EKRAN ~~~~~~~~\n\n" RESET);
    printf("      ");
    for (c = 0; c < COLS; c++) printf(" %d  ", c + 1);
    printf("\n");
    for (r = 0; r < ROWS; r++) {
        printf("   %c  ", 'A' + r);
        for (c = 0; c < COLS; c++) {
            if (seats[m][r][c] == 0) printf(GREEN "[ ] " RESET);
            else                     printf(RED   "[X] " RESET);
        }
        printf("\n");
    }
    printf("\n   " GREEN "[ ]" RESET " bo'sh    " RED "[X]" RESET " band\n");
}

/* Kino tanlash: 0..MOVIES-1 yoki -1 (xato) */
int selectMovie(void) {
    showMovies();
    int n = readInt("\n  Kino raqamini tanlang: ");
    if (n < 1 || n > MOVIES) {
        printf(RED "  Bunday kino yo'q!\n" RESET);
        return -1;
    }
    return n - 1;
}

void printTicket(const Booking *b) {
    printf(YELLOW);
    printf("\n  +--------------------------------------+\n");
    printf("  |            KINO CHIPTASI             |\n");
    printf("  +--------------------------------------+\n" RESET);
    printf("   Bron ID : %d\n", b->id);
    printf("   Mijoz   : %s\n", b->customer);
    printf("   Kino    : %s\n", movies[b->movie].name);
    printf("   Vaqt    : %s\n", movies[b->movie].time);
    printf("   O'rindiq: %c%d\n", 'A' + b->row, b->col + 1);
    printf("   Narx    : %d so'm\n", movies[b->movie].price);
    printf(YELLOW "  +--------------------------------------+\n" RESET);
}

void bookTicket(void) {
    int m, qty, i, r, c, total = 0;
    char code[20], name[30];

    m = selectMovie();
    if (m < 0) return;

    if (countFreeSeats(m) == 0) {
        printf(RED "  Afsus, bu seansda joy qolmagan!\n" RESET);
        return;
    }
    if (bookingCount >= MAX_BOOK) {
        printf(RED "  Bron limiti tugadi!\n" RESET);
        return;
    }

    clearScreen();
    printTitle();
    showSeats(m);

    qty = readInt("\n  Nechta chipta? (1-4): ");
    if (qty < 1 || qty > 4) {
        printf(RED "  Faqat 1 dan 4 gacha!\n" RESET);
        return;
    }

    printf("  Ismingiz: ");
    readLine(name, sizeof(name));
    if (strlen(name) == 0) strcpy(name, "Mehmon");

    for (i = 0; i < qty; i++) {
        while (1) {
            printf("  %d-o'rindiq kodi (masalan B4): ", i + 1);
            readLine(code, sizeof(code));
            if (!parseSeat(code, &r, &c)) {
                printf(RED "  Noto'g'ri kod! (A-%c, 1-%d)\n" RESET, 'A' + ROWS - 1, COLS);
            } else if (seats[m][r][c] == 1) {
                printf(RED "  Bu joy band, boshqasini tanlang.\n" RESET);
            } else {
                break;
            }
        }
        seats[m][r][c] = 1;

        Booking *b = &bookings[bookingCount++];
        b->id = nextId++;
        b->movie = m;
        b->row = r;
        b->col = c;
        strcpy(b->customer, name);
        b->active = 1;

        printTicket(b);
        total += movies[m].price;
    }
    printf(GREEN "\n  Muvaffaqiyatli band qilindi! Jami: %d so'm\n" RESET, total);
}

void cancelTicket(void) {
    int id, i;
    id = readInt("\n  Bekor qilinadigan Bron ID: ");
    for (i = 0; i < bookingCount; i++) {
        if (bookings[i].id == id && bookings[i].active) {
            seats[bookings[i].movie][bookings[i].row][bookings[i].col] = 0;
            bookings[i].active = 0;
            printf(GREEN "  Bron #%d bekor qilindi. %d so'm qaytariladi.\n" RESET,
                   id, movies[bookings[i].movie].price);
            return;
        }
    }
    printf(RED "  Bunday faol bron topilmadi!\n" RESET);
}

void showBookings(void) {
    int i, found = 0, total = 0;
    printf("\n  " MAGENTA "ID     Mijoz          Kino                    Joy   Narx\n" RESET);
    printf("  ----------------------------------------------------------\n");
    for (i = 0; i < bookingCount; i++) {
        if (!bookings[i].active) continue;
        printf("  %d   %-13s  %-22s  %c%d   %d\n",
               bookings[i].id, bookings[i].customer,
               movies[bookings[i].movie].name,
               'A' + bookings[i].row, bookings[i].col + 1,
               movies[bookings[i].movie].price);
        total += movies[bookings[i].movie].price;
        found++;
    }
    if (!found) printf("  Hozircha bronlar yo'q.\n");
    else        printf("\n  Jami: %d ta chipta, %d so'm\n", found, total);
}

void showMenu(void) {
    clearScreen();
    printTitle();
    printf("\n");
    printf("   " YELLOW "1." RESET " Kinolar ro'yxati\n");
    printf("   " YELLOW "2." RESET " O'rindiqlar xaritasi\n");
    printf("   " YELLOW "3." RESET " Chipta band qilish\n");
    printf("   " YELLOW "4." RESET " Bronni bekor qilish\n");
    printf("   " YELLOW "5." RESET " Mening bronlarim\n");
    printf("   " YELLOW "0." RESET " Chiqish\n");
}

/* ---------- main ---------- */
int main(void) {
    int choice, m;

    enableColors();
    memset(seats, 0, sizeof(seats));

    do {
        showMenu();
        choice = readInt("\n  Tanlovingiz: ");
        printf("\n");

        switch (choice) {
        case 1:
            showMovies();
            pauseScreen();
            break;
        case 2:
            m = selectMovie();
            if (m >= 0) showSeats(m);
            pauseScreen();
            break;
        case 3:
            bookTicket();
            pauseScreen();
            break;
        case 4:
            showBookings();
            cancelTicket();
            pauseScreen();
            break;
        case 5:
            showBookings();
            pauseScreen();
            break;
        case 0:
            printf(CYAN "  Rahmat! Yaxshi tomosha tilaymiz!\n\n" RESET);
            break;
        default:
            printf(RED "  Noto'g'ri tanlov! 0-5 oralig'ida kiriting.\n" RESET);
            pauseScreen();
        }
    } while (choice != 0);

    return 0;
}
