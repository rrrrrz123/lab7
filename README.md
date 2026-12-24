<div align="center">

# ОТЧЕТ
**по лабораторной работе №7 по курсу «Алгоритмизация и программирование»**

</div>

**Тема работы:** Изучение потоковой многозадачности.

**Выполнил:** Студент группы ИУ8-14/6 | Решетникова Таисия Сергеевна  
**Проверил:** Преподаватель Барыкин Дмитрий Васильевич

<div align="center">
Москва, МГТУ — 2026
</div>

---

## 1. ИЗУЧЕНИЕ ПОТОКОВОЙ МНОГОЗАДАЧНОСТИ В ЯЗЫКЕ СИ++

### 1.1. Цель работы
Овладение навыками разработки многопоточных программ на языке Си++ с использованием класса `std::thread`, шаблона `std::future` и функции `std::async`, а также освоение средств синхронизации потоков (`std::mutex`, `std::lock_guard`, `std::unique_lock`, `std::condition_variable`).

### 1.2. Условие задачи
**Часть 1.** Представить два варианта программы: с использованием шаблона `future` и функции `async` и с использованием класса `thread`.  
Для варианта 5 необходимо создать три отдельных потока (кроме главного):
1. Первый поток сортирует первую половину вещественного массива методом прямого включения.
2. Второй поток сортирует вторую половину вещественного массива методом прямого включения.
3. Третий поток запускается после завершения первых двух и сортирует весь массив целиком.

Каждый поток имеет своё имя (`thread1`, `thread2`, `thread3`) и печатает обработанную часть массива, выводя перед каждым значением с новой строки своё имя. Имена потоков и массив передаются в одну общую потоковую функцию через параметры. Массив предварительно заполняется случайными числами. После завершения дочерних потоков главный поток выводит сообщение об окончании работы. Требуется проверить работу программы без задержки и с задержкой 10 мс между печатью имени потока и значения.

**Часть 2.** Для своего варианта обеспечить синхронизацию потоков:
1. Обеспечить печать имени потока и значения в одну строку без разрывов двумя способами: с использованием `mutex` / `lock_guard` и с использованием `unique_lock`.
2. С помощью условной переменной (`condition_variable`) обеспечить ожидание главным потоком завершения дочерних потоков: дочерние потоки оповещают главный поток перед завершением, а главный поток после приёма каждого оповещения печатает сообщение.

---

### 1.3. Текст программ

#### Часть 1 — Вариант с `std::thread` (`part1_thread.cpp`)

```cpp
#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <cstdlib>
#include <ctime>

using namespace std;

void sortAndPrint(string name, vector<double>& arr, int left, int right, bool useDelay) {
    for (int i = left + 1; i <= right; i++) {
        double key = arr[i];
        int j = i - 1;
        while (j >= left && arr[j] > key) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }

    for (int i = left; i <= right; i++) {
        cout << name << endl;
        if (useDelay) {
            this_thread::sleep_for(chrono::milliseconds(10));
        }
        cout << arr[i] << endl;
    }
}

int main() {
    srand(static_cast<unsigned>(time(nullptr)));

    int n = 20;
    vector<double> arr(n);
    for (int i = 0; i < n; i++) {
        arr[i] = (rand() % 1000) / 10.0;
    }

    bool useDelay = true;
    int mid = n / 2;

    thread t1(sortAndPrint, "thread1", ref(arr), 0, mid - 1, useDelay);
    thread t2(sortAndPrint, "thread2", ref(arr), mid, n - 1, useDelay);

    t1.join();
    t2.join();

    thread t3(sortAndPrint, "thread3", ref(arr), 0, n - 1, useDelay);
    t3.join();

    cout << "Done" << endl;
    return 0;
}
```

#### Часть 1 — Вариант с `std::future` и `std::async` (`part1_async.cpp`)

```cpp
#include <iostream>
#include <vector>
#include <string>
#include <future>
#include <chrono>
#include <cstdlib>
#include <ctime>

using namespace std;

void sortAndPrint(string name, vector<double>& arr, int left, int right, bool useDelay) {
    for (int i = left + 1; i <= right; i++) {
        double key = arr[i];
        int j = i - 1;
        while (j >= left && arr[j] > key) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }

    for (int i = left; i <= right; i++) {
        cout << name << endl;
        if (useDelay) {
            this_thread::sleep_for(chrono::milliseconds(10));
        }
        cout << arr[i] << endl;
    }
}

int main() {
    srand(static_cast<unsigned>(time(nullptr)));

    int n = 20;
    vector<double> arr(n);
    for (int i = 0; i < n; i++) {
        arr[i] = (rand() % 1000) / 10.0;
    }

    bool useDelay = true;
    int mid = n / 2;

    auto f1 = async(launch::async, sortAndPrint, "thread1", ref(arr), 0, mid - 1, useDelay);
    auto f2 = async(launch::async, sortAndPrint, "thread2", ref(arr), mid, n - 1, useDelay);

    f1.get();
    f2.get();

    auto f3 = async(launch::async, sortAndPrint, "thread3", ref(arr), 0, n - 1, useDelay);
    f3.get();

    cout << "Done" << endl;
    return 0;
}
```

#### Часть 2 — Синхронизация потоков (`part2_sync.cpp`)

```cpp
#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <cstdlib>
#include <ctime>

using namespace std;

mutex coutMutex;
mutex cvMutex;
condition_variable cv;
int finishedCount = 0;

void worker(string name, vector<double>& arr, int left, int right, bool useLockGuard) {
    for (int i = left + 1; i <= right; i++) {
        double key = arr[i];
        int j = i - 1;
        while (j >= left && arr[j] > key) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }

    for (int i = left; i <= right; i++) {
        this_thread::sleep_for(chrono::milliseconds(10));
        if (useLockGuard) {
            lock_guard<mutex> lock(coutMutex);
            cout << name << ": " << arr[i] << endl;
        } else {
            unique_lock<mutex> lock(coutMutex);
            cout << name << ": " << arr[i] << endl;
        }
    }

    {
        lock_guard<mutex> lock(cvMutex);
        finishedCount++;
    }
    cv.notify_one();
}

int main() {
    srand(static_cast<unsigned>(time(nullptr)));

    int n = 20;
    vector<double> arr(n);
    for (int i = 0; i < n; i++) {
        arr[i] = (rand() % 1000) / 10.0;
    }

    int mid = n / 2;
    int notified = 0;

    finishedCount = 0;
    thread t1(worker, "thread1", ref(arr), 0, mid - 1, true);
    thread t2(worker, "thread2", ref(arr), mid, n - 1, true);

    while (notified < 2) {
        unique_lock<mutex> lock(cvMutex);
        cv.wait(lock, [&]() { return finishedCount > notified; });
        notified++;
        cout << "Main received notification #" << notified << endl;
    }

    t1.join();
    t2.join();

    finishedCount = 0;
    notified = 0;
    thread t3(worker, "thread3", ref(arr), 0, n - 1, false);

    {
        unique_lock<mutex> lock(cvMutex);
        cv.wait(lock, [&]() { return finishedCount >= 1; });
        cout << "Main received notification from thread3" << endl;
    }

    t3.join();
    cout << "Done" << endl;
    return 0;
}
```

---

### 1.4. Контрольный пример и результаты работы программы

**Часть 1 (без синхронизации, с задержкой 10 мс):**  
При одновременной работе `thread1` и `thread2` строки перемешиваются, а имя потока и значение элемента могут разрываться:
```text
thread1
thread2
12.4
45.8
thread1
19.2
...
thread3
12.4
...
Done
```

**Часть 2 (с синхронизацией через `lock_guard` / `unique_lock` и `condition_variable`):**  
Имя потока и значение всегда выводятся в одной строке без разрывов, а главный поток фиксирует завершение каждого дочернего потока:
```text
thread1: 12.4
thread2: 18.7
thread1: 19.2
...
Main received notification #1
Main received notification #2
thread3: 12.4
thread3: 18.7
...
Main received notification from thread3
Done
```

---

## 2. СРАВНИТЕЛЬНЫЙ АНАЛИЗ РЕЖИМОВ РАБОТЫ

| Режим работы | Используемые средства | Поведение вывода |
|---|---|---|
| Часть 1 (без задержки) | `thread` / `async` | Потоки работают параллельно, порядок строк меняется от запуска к запуску |
| Часть 1 (с задержкой 10 мс) | `thread` / `async`, `sleep_for` | Разрывы между именем потока и значением возникают заметно чаще |
| Часть 2 (синхронизация) | `mutex`, `lock_guard`, `unique_lock`, `condition_variable` | Вывод каждой пары «имя: значение» атомарен, главный поток корректно получает оповещения о завершении |

---

## 3. ВЫВОДЫ ПО РАБОТЕ

1. В ходе выполнения лабораторной работы были изучены и применены на практике два подхода к созданию потоков в C++: класс `std::thread` и асинхронный запуск через `std::async` с объектами `std::future`.
2. Без синхронизации при параллельной записи в общий поток вывода `cout` строки от разных потоков перемешиваются, а введение задержки 10 мс между печатью имени потока и числа наглядно демонстрирует проблему разрыва вывода (состояние гонки).
3. Использование мьютекса (`std::mutex`) с блокировками `std::lock_guard` и `std::unique_lock` полностью устраняет разрывы строк при выводе данных, а условная переменная `std::condition_variable` позволяет главному потоку ожидать завершения дочерних потоков и обрабатывать оповещения о каждом завершении.