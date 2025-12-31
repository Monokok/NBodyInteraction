#include <fstream>
#include <iostream>
#include <random>
#include <ctime>
#include <cstdlib>
#include <cmath>

using namespace std;

// Константы для отображения
#define W 120 // Ширина экрана в символах
#define H 40 // Высота экрана в символах

// Параметры симуляции
#define N 10      // Количество частиц
#define xmin -101.0 // Минимальная координата X
#define xmax 114.0  // Максимальная координата X  
#define ymin -137.0 // Минимальная координата Y
#define ymax 139.0  // Максимальная координата Y
#define t0 0.0      // Начальное время
#define tmax 100.0  // Конечное время
#define tau 0.5     // Шаг времени
#define m 1.0       // Масса частиц
#define A1 23.0     // Амплитуда первой силы (отталкивание)
#define A2 22.0     // Амплитуда второй силы (притяжение)
#define p1 2//23.0  // Степень для первой силы (обратно пропорционально r²)
#define p2 3//22.0  // Степень для второй силы (обратно пропорционально r³)

// Функция отрисовки частиц в консоли
void Draw(double* U) {
    static char screen[H][W + 1];

    // 1. Очистить экран
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++)
            screen[y][x] = '.'; // Точка - пустое пространство
        screen[y][W] = '\0';    // Завершающий нуль для строки
    }

    // 2. Нарисовать объекты
    for (int i = 0; i < N; i++) {
        // Получаем координаты частицы из массива состояний
        double x = U[i * 4 + 2];     // X координата
        double y = U[i * 4 + 3];    // Y координата

        // Масштабирование в диапазон
        int sx = (int)((x - xmin) * (W - 1) / (xmax - xmin));
        int sy = (int)((y - ymin) * (H - 1) / (ymax - ymin));

        //(0,0) - верхний левый угол в консоли,,
        // Инвертируем Y, так как в консоли ось Y направлена вниз
        sy = H - 1 - sy; // инвертация, чтоб движения вверх не казались движениями вниз

        // Проверка на границы и отрисовка звездочкой
        if (sx >= 0 && sx < W && sy >= 0 && sy < H)
            screen[sy][sx] = '*';
    }

    // 3. Вывод карты
    for (int y = 0; y < H; y++)
        std::cout << screen[y] << "\n";
}

// Генерация случайного числа в заданном диапазоне
double GetRandomDouble(double min, double max)
{
    double p = min + (max - min) * ((double)rand() / RAND_MAX);
    return p;
}

// Основная функция обновления состояний частиц
void Update(double* U, double* Unew)
{
    int k = 4;  // Количество параметров на одну частицу
    for (int i = 0; i < N * k; i += k)  //по всему массиву
    {
        double Vx = 0.0, Vy = 0.0;  // Суммарные силы по осям

        // Расчет суммарной силы, действующей на i-ю частицу
        for (int j = 0; j < N * k; j += k)
        {
            if (j != i) // Не учитываем взаимодействие с собой
            {
                // Разность координат между частицами
                double dx = U[j + 2] - U[i + 2];
                double dy = U[j + 3] - U[i + 3];
                double dist = sqrt(dx * dx + dy * dy); // Расстояние между частицами
                if (dist < 1e-15) continue; // Избегаем деления на ноль
                // ВЫЧИСЛЕНИЕ СИЛЫ:
                // Сила = (A1/m) * (dx/dist) / dist^(p1-1) - (A2/m) * (dx/dist) / dist^(p2-1)
                // Первое слагаемое - отталкивающая сила (~1/r^(p1-1))
                // Второе слагаемое - притягивающая сила (~1/r^(p2-1))
                Vx += ((A1 / m) * dx / pow(dist, p1)) - ((A2 / m) * dx / pow(dist, p2));
                Vy += ((A1 / m) * dy / pow(dist, p1)) - ((A2 / m) * dy / pow(dist, p2));
            }
        }

        // ОБНОВЛЕНИЕ СКОРОСТЕЙ И КООРДИНАТ (метод Эйлера):
        // U[i] - скорость по X, U[i+1] - скорость по Y
        // U[i+2] - координата X, U[i+3] - координата Y

        // Новые скорости = старые скорости + ускорение * время
        Unew[i] = U[i] + tau * Vx;                  // Vx_new = Vx_old + (F_x/m) * tau
        Unew[i + 1] = U[i + 1] + tau * Vy;

        // Новые координаты = старые координаты + скорость * время
        Unew[i + 2] = U[i + 2] + tau * Unew[i];     // X_new = X_old + Vx_new * tau
        Unew[i + 3] = U[i + 3] + tau * Unew[i + 1];

        // ОБРАБОТКА СТОЛКНОВЕНИЙ СО СТЕНКАМИ:
        // Правая стенка
        if (Unew[i + 2] > xmax)
        {
            Unew[i] = -Unew[i]; // Отражение скорости по X
            double delta = Unew[i + 2] - xmax;
            Unew[i + 2] = xmax - delta; // Отражение координаты
        }
        // Левая стенка
        if (Unew[i + 2] < xmin)
        {
            Unew[i] = -Unew[i];
            double delta = Unew[i + 2] - xmin;
            Unew[i + 2] = xmin - delta; // Отражение координаты
        }
        // Верхняя стенка
        if (Unew[i + 3] > ymax)
        {
            Unew[i + 1] = -Unew[i + 1]; // Отражение скорости по Y
            double delta = Unew[i + 3] - ymax;
            Unew[i + 3] = ymax - delta;
        }
        // Нижняя стенка
        if (Unew[i + 3] < ymin)
        {
            Unew[i + 1] = -Unew[i + 1];
            double delta = Unew[i + 3] - ymin;
            Unew[i + 3] = ymin - delta;
        }
    }
    // Копируем новые состояния в основной массив
    for (int i = 0; i < N * k; i++)
        U[i] = Unew[i];
}

int main()
{
    srand(time(0)); // Инициализация генератора случайных чисел
    int r = 4;      // Количество параметров на частицу
    int size = N * r;   // Общий размер массива состояний
    double* U = new double[size];   // Текущее состояние
    double* Unew = new double[size];    // Новое состояние (буфер)

    // Инициализация массивов нулями
    for (int i = 0; i < size; i++) {
        U[i] = 0.0;
        Unew[i] = 0.0;
    }

    // СЛУЧАЙНОЕ РАЗМЕЩЕНИЕ ЧАСТИЦ:
    // Структура данных для каждой частицы: [Vx, Vy, X, Y]
    int l = 0;
    while (l < N)
    {
        U[r * l + 2] = GetRandomDouble(xmin, xmax); // Случайная координата X
        U[r * l + 3] = GetRandomDouble(ymin, ymax); // Случайная координата Y
        l++;
    }

    // ОСНОВНОЙ ЦИКЛ СИМУЛЯЦИИ:
    clock_t start = clock();
    for (double t = t0; t <= tmax; t += tau)
    {
        //Update(U, Unew);
        //std::cout << "Value t = " << t / tau << std::endl;
        //std::cout << "Object number 1: (" << U[2] << ", " << U[3] << ")" << endl;
        Update(U, Unew);    // Обновление состояний всех частиц
        //
                // очистка консоли
        #ifdef _WIN32
                system("cls");
        #else
                system("clear");
        #endif
                Draw(U);
                cout << "t = " << t << endl;

    }
    clock_t end = clock();
    double timet = double(end - start) / CLOCKS_PER_SEC;

    // СОХРАНЕНИЕ РЕЗУЛЬТАТОВ В ФАЙЛ:
    char filename[256];
    sprintf_s(filename, "Result.txt");
    ofstream FileResult(filename);
    if (!FileResult.is_open())
    {
        cout << "Error opening the file for writing!\n";
        exit(1);
    }
    FileResult << "Time = " << timet << " s" << endl;

    // Запись финальных координат всех частиц
    l = 1;
    for (int i = 2; i < N * r; i += r, l++)
    {
        FileResult << "Object number " << l << ": (" << U[i] << ", " << U[i + 1] << ")" << endl;
    }
    FileResult.close();

    delete[] U;
    delete[] Unew;
    return 0;
}
