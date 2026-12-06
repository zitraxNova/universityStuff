
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>

// константы 
#define FIO_SIZE 100 // макс размер для файла хранения ФИО
#define DIR_NAME "students" // название папки где будут хранится анкеты студентов 

typedef struct { // typedef - позволяет создать новое имя для домена / struct - обьявляет структуру  
    char fio[FIO_SIZE]; // выделяется массив размеров 100 символов 
    int id; // хранит в себе id студенты 
    int age; // хранит в себе возраст студента 
    int course; // хранит в себе курс студента 
} Student; // имя нового типа данных 

// Создание папки для студентов
void create_directory() {
    mkdir(DIR_NAME, 0777); // права 777 чтение/запись/редакт для всез пользователей 
    // mkdir - системная функция создания дериктория 
}
// выхлоп у этого (появление папки на пк со всеми пользователями заргеннами в системе)


// Сохранение студента в отдельный файл
void save_student(Student student) {
    char filename[150]; // почему 150? Чтобы поместилось название папки id расширение файла + дополнительные символы

    sprintf(filename, "%s/%d.txt", DIR_NAME, student.id);
    // %s - строка название папки 
    // %d - целое число id студента
    // Пример students/123.txt - это если id студента равен 123

    FILE *file = fopen(filename, "w"); // если файла нет то он создается / Если уже есть, его содержимое стирается
    // w - режим записи 

    // проверка на то что открылся ли вообще файл 
    if (file == NULL) {
        printf("Ошибка создания файла!\n");
        return;
    }
// запись информации о студенте в файл ФИО/id/возраст/курс
    fprintf(file, "%s\n%d\n%d\n%d\n",
            student.fio,
            student.id,
            student.age,
            student.course);

    fclose(file); // закрытие файла после записи 
    printf("Студент успешно зарегистрирован!\n");
}

// Регистрация студента
void register_student() {
    Student student;

    printf("Введите ФИО: ");
    scanf(" %99[^\n]", student.fio);

    printf("Введите ID: ");
    scanf("%d", &student.id);

    printf("Введите возраст: ");
    scanf("%d", &student.age);

    printf("Введите курс: ");
    scanf("%d", &student.course);

    char filename[150];
    sprintf(filename, "%s/%d.txt", DIR_NAME, student.id);

    FILE *file = fopen(filename, "r");

    if (file != NULL) {
        fclose(file);
        printf("Студент с таким ID уже существует!\n");
        return;
    }

    save_student(student);
}

// Чтение анкеты студента
int read_student(int id, Student *student) {
    char filename[150];
    sprintf(filename, "%s/%d.txt", DIR_NAME, id);

    FILE *file = fopen(filename, "r");

    if (file == NULL)
        return 0;

    fscanf(file, " %99[^\n]", (*student).fio);
    fscanf(file, "%d", &(*student).id);
    fscanf(file, "%d", &(*student).age);
    fscanf(file, "%d", &(*student).course);

    fclose(file);

    return 1;
}

// Отображение конкретной анкеты
void show_student() {
    int id;
    Student student;
    printf("Введите ID студента: ");
    scanf("%d", &id);
    if (read_student(id, &student)) {
        printf("\n--- АНКЕТА СТУДЕНТА ---\n");
        printf("ФИО: %s\n", student.fio);
        printf("ID: %d\n", student.id);
        printf("Возраст: %d\n", student.age);
        printf("Курс: %d\n", student.course);
    } else {
        printf("Студент не найден!\n");
    }
}

// Общий список студентов
void show_all_students() {
    DIR *dir = opendir(DIR_NAME);
    struct dirent *entry;
    Student student;
    if (dir == NULL) {
        printf("Список студентов пуст!\n");
        return;
    }
    printf("\n ===СПИСОК СТУДЕНТОВ ===\n");
    int count = 0;
    while ((entry = readdir(dir)) != NULL) {
        int id;
        if (sscanf(entry->d_name, "%d.txt", &id) == 1) {
            if (read_student(id, &student)) {
                printf("\nID: %d | ФИО: %s | Возраст: %d | Курс: %d\n",
                       student.id, student.fio,
                       student.age, student.course);
                count++;
            }
        }
    }
    if (count == 0)
        printf("Студентов пока нет.\n");
    closedir(dir);
}

// Поиск по ФИО
void search_by_fio() {
    char fio[FIO_SIZE];
    DIR *dir = opendir(DIR_NAME);
    struct dirent *entry;
    Student student;
    int found = 0;
    printf("Введите ФИО для поиска: ");
    scanf(" %99[^\n]", fio);
    if (dir == NULL) {
        printf("Студентов нет!\n");
        return;
    }
    while ((entry = readdir(dir)) != NULL) {
        int id;
        if (sscanf(entry->d_name, "%d.txt", &id) == 1) {
            if (read_student(id, &student) &&
                strstr(student.fio, fio) != NULL) {
                printf("\n%s | ID: %d | Возраст: %d | Курс: %d\n",
                       student.fio, student.id,
                       student.age, student.course);
                found = 1;
            }
        }
    }

    if (!found)
        printf("Студент не найден!\n");
    closedir(dir);
}

// Поиск по возрасту
void search_by_age() {
    int age;
    DIR *dir = opendir(DIR_NAME);
    struct dirent *entry;
    Student student;
    int found = 0;
    printf("Введите возраст: ");
    scanf("%d", &age);
    if (dir == NULL) {
        printf("Студентов нет!\n");
        return;
    }
    while ((entry = readdir(dir)) != NULL) {
        int id;
        if (sscanf(entry->d_name, "%d.txt", &id) == 1) {
            if (read_student(id, &student) && student.age == age) {
                printf("\n%s | ID: %d | Возраст: %d | Курс: %d\n",
                       student.fio, student.id,
                       student.age, student.course);
                found = 1;
            }
        }
    }

    if (!found)
        printf("Студент не найден!\n");
    closedir(dir);
}

// Поиск по курсу
void search_by_course() {
    int course;
    DIR *dir = opendir(DIR_NAME);
    struct dirent *entry;
    Student student;
    int found = 0;
    printf("Введите курс: ");
    scanf("%d", &course);
    if (dir == NULL) {
        printf("Студентов нет!\n");
        return;
    }
    while ((entry = readdir(dir)) != NULL) {
        int id;
        if (sscanf(entry->d_name, "%d.txt", &id) == 1) {
            if (read_student(id, &student) &&
                student.course == course) {
                printf("\n%s | ID: %d | Возраст: %d | Курс: %d\n",
                       student.fio, student.id,
                       student.age, student.course);
                found = 1;
            }
        }
    }

    if (!found)
        printf("Студент не найден!\n");
    closedir(dir);
}

// Главное меню
int main() {
    int choice;
    create_directory();
    do {
        printf("\n================================\n");
        printf("       СИСТЕМА СТУДЕНТОВ\n");
        printf("================================\n");
        printf("1. Зарегистрировать студента\n");
        printf("2. Посмотреть анкету студента\n");
        printf("3. Показать всех студентов\n");
        printf("4. Поиск по ФИО\n");
        printf("5. Поиск по возрасту\n");
        printf("6. Поиск по курсу\n");
        printf("0. Выход\n");
        printf("Выберите действие: ");

        if (scanf("%d", &choice) != 1) {
            printf("Ошибка ввода!\n");
            break;
        }
        switch (choice) {
            case 1:
                register_student();
                break;
            case 2:
                show_student();
                break;
            case 3:
                show_all_students();
                break;
            case 4:
                search_by_fio();
                break;
            case 5:
                search_by_age();
                break;
            case 6:
                search_by_course();
                break;
            case 0:
                printf("Выход из программы.\n");
                break;
            default:
                printf("Неверный пункт меню!\n");
        }

    } while (choice != 0);
    return 0;
}
