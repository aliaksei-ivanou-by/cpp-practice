#include <cstdio>
#include <thread>
#include <mutex>
#include <condition_variable>

int items = 10;
std::mutex mutex;
std::condition_variable cond;

void person(int id) {
    int put_back = 0;
    int taken = 0;
    while (true) {
        std::unique_lock<std::mutex> lock(mutex); // pick up the mutex
        while ((id != items % 5) && (items > 0)) { // is it your turn to take item?
            put_back++; // it's not your turn; put back...
            cond.wait(lock); // ...and wait...
        }
        if (items == 0) break;
        --items;
        ++taken;
        lock.unlock();
        cond.notify_all();
    }
    printf("Person %d took %d items and waited %d times.\n", id, taken, put_back);
}

int main() {
    std::thread threads[5];
    for (int i = 0; i < 5; i++) {
        threads[i] = std::thread(person, i);
    }
    for (auto& ht : threads) {
        ht.join();
    }
}