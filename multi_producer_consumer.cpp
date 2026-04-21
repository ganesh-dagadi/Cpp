#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <unordered_map>
#include <utility>
#include <string>
#include <sstream>

// Always wait with a predicate because wakeups are not guarantees
// Avoid busy waiting using synchronization primitives, not sleep
// Protect shared state with a clear synchronization strategy (mutex/atomic)
// Use RAII for locks unless early unlock is intentional
// Every wait condition must include shutdown/exit paths
// Modify state under lock, then notify
// Keep critical sections minimal
// Prefer notify_one, use notify_all for broadcast events like shutdown

std::mutex mMutex;
std::condition_variable cv;
std::queue<std::pair<std::thread::id, int>> buffer;
int currNumProd = 0; // used to check if production and consumption is happening in sequence
bool isShutdownTriggered = false;
int itemsInQueue = 0;

void processData(std::pair<std::thread::id, int>& data, std::thread::id consumerId);

void producer() {
    bool isAllowed = true;
    while (true) {
        {
            // check if we are allowed to produce
            std::unique_lock<std::mutex> lock(mMutex);
            cv.wait(lock, [](){
                return buffer.size() < 10 || isShutdownTriggered;
            });
            if (isShutdownTriggered) {
                std::stringstream id;
                id << std::this_thread::get_id();
                std::cout << "Shutting down producer thread " << id.str() << std::endl;
                return;
            }
            
            buffer.push({std::this_thread::get_id(), currNumProd});
            currNumProd++;
        }
        cv.notify_one();
    }
}

void consumer() {
    
    std::pair<std::thread::id, int> readData;
    while (true) {
        //Fix 2: lock per scope
        {
            std::unique_lock<std::mutex> lock(mMutex);
            cv.wait(lock, [](){
                return !buffer.empty() || isShutdownTriggered;
            });
            if (buffer.empty() && isShutdownTriggered) {
                std::stringstream id;
                id << std::this_thread::get_id();
                std::cout << "Shutting down consumer thread " << id.str() << std::endl;
                lock.unlock();
                return;
            }
            std::swap(readData, buffer.front());
            buffer.pop();
        }
        cv.notify_one();
        processData(readData, std::this_thread::get_id());
    }
}

void processData(std::pair<std::thread::id, int>& data, std::thread::id consumerId) {
    std::stringstream ss;
    ss << data.first;
    std::stringstream consumerSs;
    consumerSs << consumerId;
    std::cout << "Thread id " << consumerSs.str() << "read data " <<  data.second << "From " << ss.str() << std::endl;
}

void handleShutdown() {
    int prevCheck = 0;
    while (true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        {
            std::lock_guard<std::mutex>lock (mMutex);
            if (currNumProd > 1e2) {
                isShutdownTriggered = true;
            }
            
        }
        if (isShutdownTriggered) {
            cv.notify_all();
            return;
        }
    }
}

int main() {
    std::thread shutdownThread(handleShutdown);
    std::thread prod1(producer);
    std::thread prod2(producer);
    std::thread prod3 (producer);

    std::thread cons1(consumer);
    std::thread cons2(consumer);
    shutdownThread.join();
    prod1.join();
    prod2.join();
    prod3.join();
    cons1.join();
    cons2.join();
}