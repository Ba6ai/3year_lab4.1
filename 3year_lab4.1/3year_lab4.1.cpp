
#include <windows.h>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// Количество цехов и максимальное количество заявок
const int n = 3;
const int k = 2;

// Размер общего буфера
const int BUFFER_SIZE = 4;

// Структура одной заявки
struct Request
{
    string material;
    int quantity;
};

// Данные одного цеха
struct ShopData
{
    int shopNumber;
    vector<Request> requests;
};

// Общий буфер
Request buffer[BUFFER_SIZE];

// Позиции записи и чтения
int writePos = 0;
int readPos = 0;

// Итоговая общая заявка
Request result[n * k];
int resultCount = 0;

// Общее количество заявок
int totalRequests = 0;

// Семафоры и мьютекс
HANDLE hSemEmpty;
HANDLE hSemFull;
HANDLE hMutex;


// Поток цеха (производитель)
DWORD WINAPI shopThread(LPVOID param)
{
    ShopData* shop = (ShopData*)param;

    for (int i = 0; i < shop->requests.size(); i++)
    {
        // Ждем свободную ячейку
        WaitForSingleObject(hSemEmpty, INFINITE);

        // Захватываем общий ресурс
        WaitForSingleObject(hMutex, INFINITE);

        // Помещаем заявку в буфер
        buffer[writePos] = shop->requests[i];

        cout << "Цех " << shop->shopNumber
            << " отправил заявку: "
            << shop->requests[i].material << " - "
            << shop->requests[i].quantity << endl;

        // Перемещаем позицию записи
        writePos = (writePos + 1) % BUFFER_SIZE;

        // Освобождаем общий ресурс
        ReleaseMutex(hMutex);

        // Увеличиваем количество заполненных ячеек
        ReleaseSemaphore(hSemFull, 1, NULL);
    }

    return 0;
}


// Поток обрабатывающего центра (потребитель)
DWORD WINAPI processingCenter(LPVOID param)
{
    for (int i = 0; i < totalRequests; i++)
    {
        // Ждем появления заявки
        WaitForSingleObject(hSemFull, INFINITE);

        // Захватываем общий ресурс
        WaitForSingleObject(hMutex, INFINITE);

        // Забираем заявку из буфера
        Request current = buffer[readPos];

        // Перемещаем позицию чтения
        readPos = (readPos + 1) % BUFFER_SIZE;

        // Ищем материал в итоговой заявке
        bool found = false;

        for (int j = 0; j < resultCount; j++)
        {
            if (result[j].material == current.material)
            {
                result[j].quantity += current.quantity;
                found = true;
                break;
            }
        }

        // Если материал новый, добавляем его
        if (!found)
        {
            result[resultCount] = current;
            resultCount++;
        }

        // Освобождаем общий ресурс
        ReleaseMutex(hMutex);

        // Увеличиваем количество свободных ячеек
        ReleaseSemaphore(hSemEmpty, 1, NULL);
    }

    return 0;
}


int main()
{
    setlocale(LC_ALL, "RU");
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    ShopData shops[n];

    // Ввод заявок от каждого цеха
    for (int i = 0; i < n; i++)
    {
        shops[i].shopNumber = i + 1;

        int count;

        cout << "\nЦех " << i + 1 << endl;
        cout << "Введите количество заявок (не более "
            << k << "): ";

        cin >> count;

        while (count < 0 || count > k)
        {
            cout << "Ошибка! Введите число от 0 до "
                << k << ": ";
            cin >> count;
        }

        for (int j = 0; j < count; j++)
        {
            Request request;

            cout << "Название материала: ";
            cin >> request.material;

            cout << "Количество: ";
            cin >> request.quantity;

            shops[i].requests.push_back(request);
            totalRequests++;
        }
    }

    // Создаем семафоры и мьютекс
    hSemEmpty = CreateSemaphore(NULL, BUFFER_SIZE,
        BUFFER_SIZE, NULL);

    hSemFull = CreateSemaphore(NULL, 0,
        BUFFER_SIZE, NULL);

    hMutex = CreateMutex(NULL, FALSE, NULL);

    // Создаем поток обрабатывающего центра
    HANDLE hCenter = CreateThread(
        NULL, 0, processingCenter, NULL, 0, NULL
    );

    // Создаем потоки цехов
    HANDLE hShops[n];

    for (int i = 0; i < n; i++)
    {
        hShops[i] = CreateThread(
            NULL, 0, shopThread, &shops[i], 0, NULL
        );
    }

    // Ожидаем завершения всех потоков цехов
    for (int i = 0; i < n; i++)
    {
        WaitForSingleObject(hShops[i], INFINITE);
        CloseHandle(hShops[i]);
    }

    // Ожидаем завершения обрабатывающего центра
    WaitForSingleObject(hCenter, INFINITE);
    CloseHandle(hCenter);

    // Вывод итоговой заявки
    cout << "\n===== ОБЩАЯ ЗАЯВКА =====\n";

    for (int i = 0; i < resultCount; i++)
    {
        cout << result[i].material << " - "
            << result[i].quantity << endl;
    }

    // Освобождаем системные объекты
    CloseHandle(hSemEmpty);
    CloseHandle(hSemFull);
    CloseHandle(hMutex);

    return 0;
}
