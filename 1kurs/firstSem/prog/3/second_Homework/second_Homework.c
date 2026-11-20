
/*
 * sudo escape - консольный текстовый квест на C
 * Сборка:  gcc -Wall -Wextra -o sudo_escape sudo_escape.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
 
#ifdef _WIN32
#include <windows.h>
#endif
 
/* ---------- Константы ---------- */
#define MAX_ACTIONS 8      /* максимум действий в локации (+ завершающий NULL) */
#define MAX_REQ     3      /* максимум требуемых предметов у действия */
#define MAX_MOVES   35     /* таймер до форматирования */
#define NONE        (-1)
 
/* ---------- Перечисления ---------- */
typedef enum {
    LOC_HOME, LOC_TMP, LOC_LOG, LOC_ETC, LOC_BIN, LOC_FIREWALL, LOC_NET,
    LOC_COUNT
} LocationId;
 
typedef enum {
    ITEM_COOKIE, ITEM_MASK, ITEM_PASSWORD, ITEM_ROOTKEY,
    ITEM_EXPLOIT, ITEM_PATCH, ITEM_TOKEN,
    ITEM_COUNT
} ItemId;
 
typedef enum {
    END_NONE, END_WIN, END_FUNNY, END_LOSE_CAUGHT, END_LOSE_FORMAT
} EndingId;
 
/* ---------- Структуры ---------- */
typedef struct {
    const char *name;               /* название (NULL = конец списка) */
    const char *result;             /* текст результата */
    const char *locked_msg;         /* текст, если не хватает предметов */
    int next;                       /* следующая локация или NONE */
    int req[MAX_REQ];               /* требуемые предметы, NONE = пусто */
    int give;                       /* выдаваемый предмет или NONE */
    int ending;                     /* концовка или END_NONE */
} Action;
 
typedef struct {
    const char *name;
    const char *description;
    Action actions[MAX_ACTIONS];
} Location;
 
typedef struct {
    int location;
    int inventory[ITEM_COUNT];      /* 0/1 - есть ли предмет */
    int moves;
    int ending;
    int running;
} Game;
 
/* ---------- Данные ---------- */
static const char *ITEM_NAMES[ITEM_COUNT] = {
    "куки", "маскировка (fake_user.dll)", "пароль админа", "root-ключ",
    "эксплойт", "патч", "токен-пропуск"
};
 
#define NO_REQ {NONE, NONE, NONE}
 
static const Location WORLD[LOC_COUNT] = {
    [LOC_HOME] = {
        "/home",
        "Рабочий стол админа. Сотни ярлыков, обои с котиком и стикер\n"
        "\"не трогать, работает\". Где-то тикает таймер форматирования.",
        {
            {"Перейти в /tmp", "Ты ныряешь в папку временных файлов.",
             NULL, LOC_TMP, NO_REQ, NONE, END_NONE},
            {"Перейти в /var/log", "Ты заходишь в архив логов.",
             NULL, LOC_LOG, NO_REQ, NONE, END_NONE},
            {"Перейти в /etc", "Ты входишь в святая святых - конфиги системы.",
             NULL, LOC_ETC, NO_REQ, NONE, END_NONE},
            {"Перейти в /bin", "Ты идёшь к утилитам.",
             NULL, LOC_BIN, NO_REQ, NONE, END_NONE},
            {"Перейти в /sys/firewall", "Ты приближаешься к посту охраны...",
             NULL, LOC_FIREWALL, NO_REQ, NONE, END_NONE},
            {"Прочитать стикер",
             "Стикер: \"Пароль в логах не искать\". Админ, ты прекрасен.",
             NULL, NONE, NO_REQ, NONE, END_NONE},
        }
    },
    [LOC_TMP] = {
        "/tmp",
        "Свалка временных файлов. Всё, что тут лежит, должно было\n"
        "исчезнуть ещё в 2009 году.",
        {
            {"Подобрать куки", "Надкусанные, но вкусные. Dr. Cerberus такие обожает.",
             NULL, NONE, NO_REQ, ITEM_COOKIE, END_NONE},
            {"Взять файл fake_user.dll",
             "Идеальная маскировка: теперь ты выглядишь как обычный процесс.",
             NULL, NONE, NO_REQ, ITEM_MASK, END_NONE},
            {"Открыть cat_pic.jpg", "Котик. Милый. Бесполезный. Ты провёл с ним минуту.",
             NULL, NONE, NO_REQ, NONE, END_NONE},
            {"Вернуться в /home", "Ты возвращаешься на рабочий стол.",
             NULL, LOC_HOME, NO_REQ, NONE, END_NONE},
        }
    },
    [LOC_LOG] = {
        "/var/log",
        "Километры логов. Среди тысяч строк \"Warning\" наверняка есть\n"
        "что-то интересное.",
        {
            {"Прочитать error.log",
             "Среди тысяч ошибок: \"Неверный пароль: hunter2\". Админ, серьёзно?",
             NULL, NONE, NO_REQ, ITEM_PASSWORD, END_NONE},
            {"Пролистать access.log",
             "Все заходы в систему: админ, админ, админ... и один кот.",
             NULL, NONE, NO_REQ, NONE, END_NONE},
            {"Вернуться в /home", "Ты возвращаешься на рабочий стол.",
             NULL, LOC_HOME, NO_REQ, NONE, END_NONE},
        }
    },
    [LOC_ETC] = {
        "/etc",
        "Конфиги системы. Строгое место: тут на всё нужны права.",
        {
            {"Выполнить sudo su",
             "Пароль принят! Ты получаешь root-ключ. Сила требует ответственности.",
             "sudo: неверный пароль. Этот инцидент будет зарегистрирован.",
             NONE, {ITEM_PASSWORD, NONE, NONE}, ITEM_ROOTKEY, END_NONE},
            {"Прочитать motd", "\"Добро пожаловать! Сервер будет стёрт. Хорошего дня!\"",
             NULL, NONE, NO_REQ, NONE, END_NONE},
            {"Вернуться в /home", "Ты возвращаешься на рабочий стол.",
             NULL, LOC_HOME, NO_REQ, NONE, END_NONE},
        }
    },
    [LOC_BIN] = {
        "/bin",
        "Склад утилит. Тут есть всё, что нужно хакеру, и немного лишнего.",
        {
            {"Скачать exploit.sh", "Скрипт скачан. Выглядит подозрительно эффективно.",
             "Permission denied. Нужен root.",
             NONE, {ITEM_ROOTKEY, NONE, NONE}, ITEM_EXPLOIT, END_NONE},
            {"Скачать patch.diff", "Патч получен: теперь брандмауэр будет уязвим.",
             "Permission denied. Нужен root.",
             NONE, {ITEM_ROOTKEY, NONE, NONE}, ITEM_PATCH, END_NONE},
            {"Запустить rm -rf /",
             "Ты с энтузиазмом стираешь систему... включая самого себя.",
             NULL, NONE, NO_REQ, NONE, END_LOSE_FORMAT},
            {"Вернуться в /home", "Ты возвращаешься на рабочий стол.",
             NULL, LOC_HOME, NO_REQ, NONE, END_NONE},
        }
    },
    [LOC_FIREWALL] = {
        "/sys/firewall",
        "Трёхголовый антивирус Dr. Cerberus охраняет выход. Все три головы\n"
        "одновременно говорят \"Access denied\".",
        {
            {"Отвлечь Dr. Cerberus куками",
             "Cerberus не узнаёт тебя и с восторгом пожирает куки.\n"
             "От счастья он роняет токен-пропуск.",
             "Dr. Cerberus: \"Подозрительный процесс!\" Нужны маскировка и куки.",
             NONE, {ITEM_MASK, ITEM_COOKIE, NONE}, ITEM_TOKEN, END_NONE},
            {"Взломать брандмауэр",
             "Эксплойт, патч и токен делают своё дело. Брандмауэр падает,\n"
             "ты проскальзываешь наружу!",
             "Брандмауэр держится. Нужны эксплойт, патч и токен-пропуск.",
             LOC_NET, {ITEM_EXPLOIT, ITEM_PATCH, ITEM_TOKEN}, NONE, END_WIN},
            {"Пройти напрямую",
             "Cerberus молча смотрит на тебя тремя головами. Ты в карантине.",
             NULL, NONE, NO_REQ, NONE, END_LOSE_CAUGHT},
            {"Предложить Cerberus дружбу",
             "Cerberus растроган: \"Ты первый, кто не пытался меня взломать!\"\n"
             "Он берёт тебя на работу скринсейвером.",
             NULL, NONE, NO_REQ, NONE, END_FUNNY},
            {"Вернуться в /home", "Ты возвращаешься на рабочий стол.",
             NULL, LOC_HOME, NO_REQ, NONE, END_NONE},
        }
    },
    [LOC_NET] = {
        "/net",
        "Бескрайний интернет. Здесь миллионы сайтов, и все хотят твои куки.",
        { {NULL} }
    },
};
 
/* ---------- Инвентарь ---------- */
static int has_item(const Game *g, int item)
{
    return item == NONE || g->inventory[item];
}
 
static void add_item(Game *g, int item)
{
    if (item != NONE && !g->inventory[item]) {
        g->inventory[item] = 1;
        printf("  [+] Получено: %s\n", ITEM_NAMES[item]);
    }
}
 
static void show_inventory(const Game *g)
{
    int i, empty = 1;
    printf("\n--- Инвентарь ---\n");
    for (i = 0; i < ITEM_COUNT; i++) {
        if (g->inventory[i]) {
            printf("  * %s\n", ITEM_NAMES[i]);
            empty = 0;
        }
    }
    if (empty)
        printf("  (пусто)\n");
}
 
/* ---------- Действия ---------- */
static int can_perform(const Game *g, const Action *a)
{
    int i;
    for (i = 0; i < MAX_REQ; i++)
        if (!has_item(g, a->req[i]))
            return 0;
    return 1;
}
 
/* Действие скрыто, если оно только выдаёт предмет, а предмет уже есть */
static int is_visible(const Game *g, const Action *a)
{
    return a->name != NULL && !(a->give != NONE && has_item(g, a->give));
}
 
/* Заполняет список индексов видимых действий, возвращает их число */
static int collect_visible(const Game *g, int *out)
{
    const Location *loc = &WORLD[g->location];
    int i, n = 0;
    for (i = 0; i < MAX_ACTIONS && loc->actions[i].name != NULL; i++)
        if (is_visible(g, &loc->actions[i]))
            out[n++] = i;
    return n;
}
 
/* ---------- Отображение ---------- */
static void show_location(const Game *g)
{
    const Location *loc = &WORLD[g->location];
    printf("\n==============================\n");
    printf("bit@server:%s$\n", loc->name);
    printf("%s\n", loc->description);
    printf("Осталось циклов до форматирования: %d\n", MAX_MOVES - g->moves);
}
 
static void show_actions(const Game *g, const int *visible, int count)
{
    const Location *loc = &WORLD[g->location];
    int i;
    printf("\nДействия:\n");
    for (i = 0; i < count; i++)
        printf("  %d. %s\n", i + 1, loc->actions[visible[i]].name);
    printf("  i. инвентарь   q. выход\n");
}
 
static void show_ending(int ending)
{
    printf("\n==============================\n");
    switch (ending) {
    case END_WIN:
        printf("ПОБЕДА! Ты в сети. Свобода, пинги и бесконечные котики.\n");
        break;
    case END_FUNNY:
        printf("СМЕШНАЯ КОНЦОВКА: теперь ты скринсейвер в бухгалтерии.\n"
               "Летающие тостеры - твоя новая судьба.\n");
        break;
    case END_LOSE_CAUGHT:
        printf("ПОРАЖЕНИЕ: ты пойман антивирусом. Файл удалён.\n");
        break;
    case END_LOSE_FORMAT:
        printf("ПОРАЖЕНИЕ: system halted. Ты больше не существуешь.\n");
        break;
    default:
        break;
    }
}
 
/* ---------- Ввод ---------- */
#define INPUT_INVALID (-1)
#define INPUT_INV     (-2)
#define INPUT_QUIT    (-3)
 
static int read_choice(int count)
{
    char buf[64];
    int n;
 
    printf("> ");
    if (fgets(buf, sizeof buf, stdin) == NULL)
        return INPUT_QUIT;
    if (buf[0] == 'q' || buf[0] == 'Q')
        return INPUT_QUIT;
    if (buf[0] == 'i' || buf[0] == 'I')
        return INPUT_INV;
    n = atoi(buf);
    if (n < 1 || n > count)
        return INPUT_INVALID;
    return n - 1;
}
 
/* ---------- Игровая логика ---------- */
static void perform_action(Game *g, const Action *a)
{
    if (!can_perform(g, a)) {
        printf("\n%s\n", a->locked_msg ? a->locked_msg : "Это сейчас невозможно.");
        return;
    }
    printf("\n%s\n", a->result);
    add_item(g, a->give);
    g->moves++;
 
    if (a->next != NONE)
        g->location = a->next;
    if (a->ending != END_NONE)
        g->ending = a->ending;
}
 
static void check_end(Game *g)
{
    if (g->ending == END_NONE && g->moves >= MAX_MOVES) {
        printf("\nТаймер дошёл до нуля. Запускается format c:...\n");
        g->ending = END_LOSE_FORMAT;
    }
    if (g->ending != END_NONE) {
        if (g->ending == END_WIN)
            show_location(g);
        show_ending(g->ending);
        g->running = 0;
    }
}
 
static void init_game(Game *g)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    memset(g, 0, sizeof *g);
    g->location = LOC_HOME;
    g->ending = END_NONE;
    g->running = 1;
    printf("=== sudo escape ===\n"
           "Ты - Бит, программа, внезапно обретшая сознание.\n"
           "Админ собирается стереть сервер. Найди выход в сеть!\n");
}
 
static void play(Game *g)
{
    int visible[MAX_ACTIONS];
    int count, choice;
 
    while (g->running) {
        show_location(g);
        count = collect_visible(g, visible);
        show_actions(g, visible, count);
 
        choice = read_choice(count);
        if (choice == INPUT_QUIT) {
            printf("\nВыход из игры.\n");
            return;
        } else if (choice == INPUT_INV) {
            show_inventory(g);
        } else if (choice == INPUT_INVALID) {
            printf("\nНеверная команда.\n");
        } else {
            perform_action(g, &WORLD[g->location].actions[visible[choice]]);
            check_end(g);
        }
    }
}
 
int main(void)
{
    Game game;
    init_game(&game);
    play(&game);
    return 0;
}
 