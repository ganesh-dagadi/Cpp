#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>

std::queue<int> q;
std::mutex mMutex;
std::condition_variable cv;
void producer() {
    int currNum = 0;
    while (currNum < 1e2) {
        {
            std::lock_guard<std::mutex> mLock(mMutex);
            for (int i = 0 ; i < 10 ; i++) {
                std::cout << "Producer: " <<  currNum << "\n";
                q.push(currNum);
                currNum++;
            }
        }
        cv.notify_all();
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

int main() {
    int prevNum = 0;
    std::thread producerThread(producer);
    std::unique_lock<std::mutex> mLock(mMutex);
    while (prevNum < 1e2 - 1) {
        cv.wait(mLock, [](){
            return !q.empty();
        });
        while (!q.empty()) {
            prevNum = q.front();
            std::cout << "Consumer : " << prevNum << "\n";
            q.pop();
        }
    }
    producerThread.join();
    return 0;
}
