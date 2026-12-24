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