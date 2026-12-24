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