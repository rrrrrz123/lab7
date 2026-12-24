#include <iostream>
#include <vector>
#include <string>
#include <future>
#include <chrono>
#include <cstdlib>
#include <ctime>

#ifdef _WIN32
#include <windows.h>
#else
#include <thread>
#endif

using namespace std;

void pauseMs(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    this_thread::sleep_for(chrono::milliseconds(ms));
#endif
}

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
            pauseMs(10);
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